template<typename T>
void add_shared(std::shared_ptr<lavi::lang::klass> klass)
{
  std::map<std::string_view, lavi::lang::function> instance_functions = {
    /// @brief Add a number.
    { "+", OPERATOR(+, T) },
  };
  if constexpr (std::is_same_v<T, lavi::lang::int_t>) {
    /// @brief Calculate the remainder.
    klass->instance_functions["%"] = create_function("%");
  }
}
