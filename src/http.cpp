#include "lavi/lang/http.hpp"

#include <cstring>
#include <stdexcept>

#define ASIO_STANDALONE
#ifdef _WIN32
#   ifndef _WIN32_WINNT
#      define _WIN32_WINNT 0x0601  // Minimum Windows version is Windows 7
#   endif
#endif

#include <asio.hpp>

namespace lavi
{
    namespace lang
    {
        namespace http
        {
            response::response(response&& other)
            {
                status_code = other.status_code;
                status_text = std::move(other.status_text);
                header_lines = std::move(other.header_lines);
                headers = std::move(other.headers);
                raw_body = std::move(other.raw_body);
            }

            response::~response()
            {
            }

            std::string_view response::text()
            {
                if(!is_text())
                {
                    throw std::runtime_error("Trying to access response body as text, but Content-Type is not text/plain or text/html");
                }

                if(!raw_body.size()) {
                    return "";
                }

                return std::string_view(reinterpret_cast<const char*>(raw_body.data()), raw_body.size());
            }

            bool response::is_text() const
            {
                auto content_type = headers.find("content-type");
                return content_type->second.starts_with("text/plain") || content_type->second.starts_with("text/html");
            }

            static void read_until(asio::ip::tcp::socket& socket, char delimiter, std::string& out)
            {
                asio::error_code ec;
                uint8_t byte_read;
                while(asio::read(socket, asio::buffer(&byte_read, 1), ec))
                {
                    if(ec) {
                        throw asio::system_error(ec);
                    }

                    out.push_back(byte_read);

                    if(byte_read == delimiter)
                    {
                        break;
                    }

                }
            }

            static std::string read_word(asio::ip::tcp::socket& socket)
            {
                asio::error_code ec;

                std::string word;
                word.reserve(8);

                read_until(socket, ' ', word);

                word.pop_back(); // Remove the space

                return word;
            }

            static std::string read_line(asio::ip::tcp::socket& socket)
            {
                asio::error_code ec;

                std::string line;
                line.reserve(32);

                read_until(socket, '\n', line);

                line.pop_back(); // Remove the \r
                line.pop_back(); // Remove the \n

                return line;
            }

            response get(std::string_view url)
            {
                std::string_view port;
                std::string_view host;
                std::string_view path;
                size_t host_size = 0;
                if(url.starts_with("http://"))
                {
                    port = "80";
                    url.remove_prefix(7);
                } else if(url.starts_with("https://"))
                {
                    port = "443";
                    url.remove_prefix(8);
                }
                while(host_size < url.size() && url[host_size] != '/')
                {
                    host_size++;
                }
                host = url.substr(0, host_size);
                path = url.substr(host_size);
                // std::cout << "host: " << host << std::endl;
                // std::cout << "path: " << path << std::endl;
                // std::cout << "port: " << port << std::endl;
                response res;
                asio::io_context io_context;
                asio::ip::tcp::resolver resolver(io_context);
                asio::ip::tcp::resolver::results_type endpoints = resolver.resolve(host, "http");
                asio::ip::tcp::socket socket(io_context);
                asio::connect(socket, endpoints);
                std::string request;
                request.reserve(url.size() + 60);
                request.append("GET ");
                request.append(path);
                request.append(" HTTP/1.1\r\nHost: ");
                request.append(host);
                request.append("\r\nUser-Agent: Lavi");
                request.append("\r\nConnection: close\r\n\r\n");
                asio::write(socket, asio::buffer(request));

                char response_first_5_bytes[5];
                asio::error_code ec;
                if(asio::read(socket, asio::buffer(response_first_5_bytes), asio::transfer_exactly(5), ec) != 5)
                {
                    throw std::runtime_error("Failed to read first 5 bytes of HTTP response: " + ec.message());
                }

                if(std::strncmp(response_first_5_bytes, "HTTP/", 5) != 0)
                {
                    throw std::runtime_error("Invalid HTTP response not starting with 'HTTP/'. Starting with: " + std::string(response_first_5_bytes, 5));
                }

                std::string http_version = read_word(socket);

                if(http_version != "1.1" && http_version != "1.0")
                {
                    throw std::runtime_error("Unsupported HTTP version: " + http_version);
                }

                std::string status_code_str = read_word(socket);

                if(status_code_str.size() != 3)
                {
                    throw std::runtime_error("Invalid HTTP status code: " + status_code_str);
                }

                size_t index;
                res.status_code = std::stoi(status_code_str, &index);

                if (index != status_code_str.size())
                {
                    throw std::runtime_error("Invalid HTTP status code: " + status_code_str);
                }

                res.status_text = read_line(socket);
                std::string header_line = read_line(socket);
                do
                {
                    res.header_lines.push_back(header_line);

                    char* key_end = res.header_lines.back().data();
                    const char* end = res.header_lines.back().data() + res.header_lines.back().size();

                    while(key_end < res.header_lines.back().data() + res.header_lines.back().size() && *key_end != ':')
                    {
                        if(isalpha(*key_end))
                        {
                            *key_end = std::tolower(*key_end);
                        }

                        key_end++;
                    }

                    if (key_end < end)
                    {
                        std::string_view key(res.header_lines.back().data(), key_end);

                        std::string_view value(key_end + 2, end - key_end - 2);
                        res.headers[key] = value;
                    }
                    // Next header line
                    header_line = read_line(socket);
                } while(header_line.size());

                auto content_length_header = res.headers.find("content-length");

                if (content_length_header != res.headers.end()) {
                    auto content_length_string = content_length_header->second;
                    size_t index;
                    size_t content_length = std::stoul(std::string(content_length_string), &index);

                    if (index != content_length_string.size()) {
                        throw std::runtime_error("Invalid Content-Length header: " + std::string(content_length_string));
                    }

                    res.raw_body.resize(content_length);

                    asio::error_code ec;
                    asio::read(socket, asio::buffer(res.raw_body), asio::transfer_exactly(content_length), ec);

                    if (ec) {
                        throw std::runtime_error("Failed to read HTTP response body: " + ec.message());
                    }
                } else {
                    auto transfer_encoding_header = res.headers.find("transfer-encoding");

                    if (transfer_encoding_header != res.headers.end() && transfer_encoding_header->second == "chunked") {
                        std::string chunk_size_str;
                        while (true) {
                            chunk_size_str.clear();
                            read_until(socket, '\n', chunk_size_str);
                            size_t chunk_size = std::stoul(chunk_size_str, nullptr, 16);

                            if (chunk_size == 0) {
                                break;
                            }

                            res.raw_body.resize(res.raw_body.size() + chunk_size);

                            asio::error_code ec;
                            asio::read(socket, asio::buffer(res.raw_body.data() + res.raw_body.size() - chunk_size, chunk_size), asio::transfer_exactly(chunk_size), ec);

                            if (ec) {
                                throw std::runtime_error("Failed to read HTTP response body: " + ec.message());
                            }

                            chunk_size_str.clear();

                            read_until(socket, '\n', chunk_size_str);

                            if(chunk_size_str != "\r\n") {
                                throw std::runtime_error("Malformed chunked HTTP response");
                            }
                        }
                    }
                }

                return res;
            }
        };
    };
};
