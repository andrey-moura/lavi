#include "lavi/lang/lang.hpp"
#include "lavi/lang/interpreter.hpp"
#include "lavi/lang/classes.hpp"
#include "lavi/lang/api.hpp"

#include "andy/console.hpp"

extern void create_false_class();
extern void create_andy_config_class();
extern void create_array_class();
extern void create_class_class();
extern void create_hash_class();
extern void create_directory_class();
extern void create_double_class();
extern void create_false_class();
extern void create_file_class();
extern void create_float_class();
extern void create_integer_class();
extern void create_null_class();
extern void create_path_class();
extern void create_string_class();
extern void create_system_class();
extern void create_true_class();
extern void create_function_class();
extern void create_exception_class();
extern void create_random_class();
extern void create_high_resolution_time_class();
extern void create_math_class();

// Define global classes
namespace lavi
{
  namespace lang
  {
    std::vector<std::shared_ptr<lavi::lang::klass>> builtin_classes;
    bool classes_created = false;

    const std::shared_ptr<lavi::lang::function>& default_init();

    std::shared_ptr<lavi::lang::klass> false_class;
    std::shared_ptr<lavi::lang::klass> true_class;
    std::shared_ptr<lavi::lang::klass> string_class;
    std::shared_ptr<lavi::lang::klass> integer_class;
    std::shared_ptr<lavi::lang::klass> double_class;
    std::shared_ptr<lavi::lang::klass> float_class;
    std::shared_ptr<lavi::lang::klass> file_class;
    std::shared_ptr<lavi::lang::klass> array_class;
    std::shared_ptr<lavi::lang::klass> null_class;
    std::shared_ptr<lavi::lang::klass> hash_class;
    std::shared_ptr<lavi::lang::klass> system_class;
    std::shared_ptr<lavi::lang::klass> path_class;
    std::shared_ptr<lavi::lang::klass> andy_config_class;
    std::shared_ptr<lavi::lang::klass> class_class;
    std::shared_ptr<lavi::lang::klass> function_class;
    std::shared_ptr<lavi::lang::klass> exception_class;
    std::shared_ptr<lavi::lang::klass> no_function_error_class;
    std::shared_ptr<lavi::lang::klass> runtime_error_class;
    std::shared_ptr<lavi::lang::klass> undefined_class_error_class;
    std::shared_ptr<lavi::lang::klass> type_error_class;
    std::shared_ptr<lavi::lang::klass> random_class;
  }
}

void lavi::lang::klass::create_builtin_classes()
{
  // FIRST
  create_class_class();
  create_false_class();
  create_true_class();
  create_string_class();
  create_integer_class();
  create_double_class();
  create_float_class();
  create_file_class();
  create_array_class();
  create_null_class();
  create_hash_class();
  create_system_class();
  create_path_class();
  create_andy_config_class();
  create_function_class();
  create_exception_class();
  // These are not named on Interpreter because they are not used too often
  // Some of the one which are named should be moved to here soon.
  create_directory_class();
  create_random_class();
  create_high_resolution_time_class();
  create_math_class();
}

lavi::lang::klass::klass(std::string_view __name, std::vector<lavi::lang::function> __methods)
  : name(std::move(__name))
{
  for(auto& method : __methods) {
    if(method.storage_type == function_storage_type::class_function) {
      functions[method.name] = std::make_shared<lavi::lang::function>(std::move(method));
    } else {
      instance_functions[method.name] = std::make_shared<lavi::lang::function>(std::move(method));
    }
  }

  lavi::console::log_debug("{}#Class created", name);
}

lavi::lang::klass::~klass()
{
  lavi::console::log_debug("{}#Class destroyed", name);
}

// Creates a function from the block given to the current context
static std::shared_ptr<lavi::lang::function> function_from_given_block(lavi::lang::interpreter* interpreter, std::string_view name)
{
  auto& context = interpreter->current_context;

  if(!context->given_block) {
    throw lavi::lang::exception(
      interpreter,
      "No block given to define_function",
      lavi::lang::runtime_error_class
    );
  }

  std::vector<std::string> params;

  if(auto* params_node = context->given_block->child_from_type(lavi::lang::parser::ast_node_type::ast_node_fn_params)) {
    params.reserve(params_node->childrens().size());

    for(auto& param : params_node->childrens()) {
      if(param.type() != lavi::lang::parser::ast_node_type::ast_node_declname) {
        throw lavi::lang::exception(
          interpreter,
          "The block given to define_function only accepts parameters without default values",
          lavi::lang::runtime_error_class
        );
      }

      params.push_back(std::string(param.token().content));
    }
  }

  auto function = std::make_shared<lavi::lang::function>(name, std::move(params), *context->given_block);
  function->storage_type = lavi::lang::function_storage_type::instance_function;
  function->lexical_context = context->given_block_lexical_context;

  if(context->caller_node) {
    if(auto* name_node = context->caller_node->child_from_type(lavi::lang::parser::ast_node_type::ast_node_declname)) {
      function->position = name_node->token();
    }
  }

  if(function->lexical_context) {
    if(function->lexical_context->given_block) {
      function->lexical_given_block = *function->lexical_context->given_block;
    }

    for(auto ctx = function->lexical_context; ctx; ctx = ctx->lexical_parent) {
      if(!ctx->is_captured) {
        ctx->is_captured = true;
        interpreter->captured_contexts.push_back(ctx);
      }
    }
  }

  return function;
}

// The init of the classes which do not define one. It is only one object, so api::call can recognize it.
const std::shared_ptr<lavi::lang::function>& lavi::lang::default_init()
{
  /// @brief Initialize the object. By default, it only calls the init of the base
  /// class, with the same parameters.
  /// @return null.
  static const auto function = lavi::lang::function::create("init", [](lavi::lang::interpreter* interpreter) {
    auto base_instance = interpreter->current_context->self->base_instance;
    if(base_instance) {
      lavi::lang::api::call(
        interpreter,
        "init",
        base_instance,
        interpreter->current_context->positional_params,
        interpreter->current_context->named_params
      );
    }
    return nullptr;
  });

  return function;
}

static std::shared_ptr<lavi::lang::object> functions_to_object(
  lavi::lang::interpreter* interpreter,
  const std::map<std::string, std::shared_ptr<lavi::lang::function>, std::less<>>& functions
)
{
  std::vector<std::shared_ptr<lavi::lang::object>> objects;
  objects.reserve(functions.size());

  for(const auto& [name, function] : functions) {
    objects.push_back(lavi::lang::api::to_object(interpreter, function));
  }

  return lavi::lang::api::to_object(interpreter, std::move(objects));
}

std::shared_ptr<lavi::lang::klass> lavi::lang::klass::create(std::string_view name, source_position position)
{
  auto klass = std::make_shared<lavi::lang::klass>(name);
  klass->position = std::move(position);

  /// @brief Define a function of the objects of the class, with the given block as its
  /// code.
  /// @param name A String with the name of the function.
  /// @return null.
  /// @throws lavi::lang::exception A TypeError when name is not a String, or a
  /// RuntimeError when no block is given.
  klass->define_function("define_function", { "name" }, [klass](lavi::lang::interpreter* interpreter) -> std::shared_ptr<lavi::lang::object> {
    auto name = interpreter->current_context->positional_params[0];

    if(name->klass != lavi::lang::string_class) {
      throw lavi::lang::exception(
        interpreter,
        "The name given to define_function must be a String, but it is a " + name->klass->name,
        lavi::lang::type_error_class
      );
    }

    const std::string& function_name = name->as<std::string>();
    klass->instance_functions[function_name] = function_from_given_block(interpreter, function_name);

    return nullptr;
  });

  /// @brief Get the classes which have this one as their base.
  /// @return An Array of classes.
  klass->define_function("subclasses", [klass](lavi::lang::interpreter* interpreter) {
    std::vector<std::shared_ptr<lavi::lang::object>> subclasses;
    subclasses.reserve(klass->deriveds.size());

    for(auto& klass : klass->deriveds) {
      subclasses.push_back(lavi::lang::api::to_object(interpreter, klass));
    }

    return lavi::lang::api::to_object(interpreter, std::move(subclasses));
  });

  /// @brief Get the functions of the class, including the ones which all classes have.
  /// @return An Array of Function, sorted by name.
  klass->define_function("functions", [klass](lavi::lang::interpreter* interpreter) {
    return functions_to_object(interpreter, klass->functions);
  });

  /// @brief Get the functions of the objects of the class, including the ones which all
  /// classes have. The functions of the base class are not included.
  /// @return An Array of Function, sorted by name.
  klass->define_function("instance_functions", [klass](lavi::lang::interpreter* interpreter) {
    return functions_to_object(interpreter, klass->instance_functions);
  });

  /// @brief Get where the class is defined, in C++ or in Lavi.
  /// @return A Hash with the file, a String, and the line, an Integer which starts at 1.
  /// It is null when the position is not known.
  klass->define_function("position", [klass](lavi::lang::interpreter* interpreter) {
    return klass->position.to_object(interpreter);
  });

  auto type_instance_function = klass->instance_functions.find("class");

  if(type_instance_function == klass->instance_functions.end()) {
    /// @brief Get the class of the object.
    /// @return The class.
    klass->define_instance_function("class", [klass](lavi::lang::interpreter* interpreter) {
      return lavi::lang::api::to_object(interpreter, klass);
    });
  }

  auto is_a_instance_function = klass->instance_functions.find("is_a?");

  if(is_a_instance_function == klass->instance_functions.end()) {
    /// @brief Check if the object is of a class, or of a class derived from it.
    /// @param other The class.
    /// @return True if it is, false otherwise.
    klass->define_instance_function("is_a?", { "other" }, [klass](lavi::lang::interpreter* interpreter) {
      auto other_object = interpreter->current_context->positional_params[0];
      auto other_class = other_object->as<std::shared_ptr<lavi::lang::klass>>();

      return lavi::lang::api::to_object(interpreter, lavi::lang::api::is_a(interpreter, interpreter->current_context->self, other_class));
    });
  }

  auto init_instance_function = klass->instance_functions.find("init");

  if(init_instance_function == klass->instance_functions.end()) {
    klass->instance_functions["init"] = lavi::lang::default_init();
  }

  /// @brief Run a block with this object as self. Without a block, it runs the block
  /// given to the function which calls it.
  /// @return The value of the block.
  /// @throws lavi::lang::exception A RuntimeError when there is no block.
  klass->define_instance_function("instance_eval", [](lavi::lang::interpreter* interpreter) {
    auto object = interpreter->current_context->self;
    auto* block = interpreter->current_context->given_block;
    auto native_block = interpreter->current_context->given_native_block;
    auto lexical_context = interpreter->current_context->given_block_lexical_context;

    if(!block && !native_block && lexical_context) {
      block = lexical_context->given_block;
      native_block = lexical_context->given_native_block;
      lexical_context = lexical_context->given_block_lexical_context;
    }

    if(!block && native_block) {
      return interpreter->execute_native_block(native_block, {}, object->shared_from_this());
    }

    if(!block) {
      throw lavi::lang::exception(
        interpreter,
        "No block given to instance_eval",
        lavi::lang::runtime_error_class
      );
    }

    auto block_context = std::make_shared<lavi::lang::interpreter_context>();
    block_context->is_block_context = true;
    block_context->set_lexical_parent_of_block(lexical_context);
    interpreter->stack.push_back(block_context);
    interpreter->update_current_context();
    interpreter->set_current_context_object(object);

    auto ret = interpreter->execute_inline(*block->block());

    interpreter->pop_context();

    return ret;
  });

  if(!klass->instance_functions.contains("dup")) {
    /// @brief Copy the object. The attributes and the items are not copied, so both
    /// objects have the same ones. The init function is not called.
    /// @return The new object.
    klass->define_instance_function("dup", [](lavi::lang::interpreter* interpreter) {
      return interpreter->current_context->self->native_copy();
    });
  }

  auto to_string_instance_function = klass->instance_functions.find("to_string");

  if(to_string_instance_function == klass->instance_functions.end()) {
    /// @brief Convert the object to a string.
    /// @return A String with the default representation of the object.
    klass->define_instance_function("to_string", [klass](lavi::lang::interpreter* interpreter) {
      return lavi::lang::api::to_object(interpreter, interpreter->current_context->self->default_string_representation());
    });
  }

  auto hash_instance_function = klass->instance_functions.find("hash");

  if(hash_instance_function == klass->instance_functions.end()) {
    /// @brief Calculate the hash of the object, used to find it as a key of a Hash.
    /// @return An Integer, which is different for each object.
    klass->define_instance_function("hash", [klass](lavi::lang::interpreter* interpreter) {
      // Default hash: the pointer of the object
      auto object = interpreter->current_context->self;
      void* ptr = object.get();
      std::hash<void*> hasher;
      size_t hash_value = hasher(ptr);
      return lavi::lang::api::to_object(interpreter, static_cast<lavi::lang::int_t>(hash_value));
    });
  }

  auto eq_function = klass->functions.find("==");

  if(eq_function == klass->functions.end()) {
    /// @brief Check if the class is the same as another object.
    /// @param other The object to compare. It can be of any class.
    /// @return True if it is the same class, false otherwise.
    klass->define_function("==", { "other" }, [klass](lavi::lang::interpreter* interpreter) {
      if(interpreter->current_context->positional_params[0]->klass != lavi::lang::class_class) {
        return lavi::lang::api::to_object(interpreter, false);
      }

      return lavi::lang::api::to_object(
        interpreter,
        interpreter->current_context->positional_params[0]->as<std::shared_ptr<lavi::lang::klass>>() == interpreter->current_context->klass
      );
    });
  }

  auto eq_instance_function = klass->instance_functions.find("==");

  if(eq_instance_function == klass->instance_functions.end()) {
    /// @brief Check if another object is this same object.
    /// @param other The object to compare. It can be of any class.
    /// @return True if they are the same object, false otherwise.
    klass->define_instance_function("==", { "other" }, [klass](lavi::lang::interpreter* interpreter) {
      auto object = interpreter->current_context->self.get();
      auto other_object = interpreter->current_context->positional_params[0].get();

      // Default equality: compare the pointers of the objects
      return lavi::lang::api::to_object(interpreter, object == other_object);
    });
  }

  auto ne_instance_function = klass->instance_functions.find("!=");

  if(ne_instance_function == klass->instance_functions.end()) {
    /// @brief Check if another object is not this same object.
    /// @param other The object to compare. It can be of any class.
    /// @return False if they are the same object, true otherwise.
    klass->define_instance_function("!=", { "other" }, [klass](lavi::lang::interpreter* interpreter) {
      auto object = interpreter->current_context->self.get();
      auto other_object = interpreter->current_context->positional_params[0].get();

      // Default inequality: compare the pointers of the objects
      return lavi::lang::api::to_object(interpreter, object != other_object);
    });
  }

  auto ne_function = klass->functions.find("!=");

  if(ne_function == klass->functions.end()) {
    /// @brief Check if the class is different from another object.
    /// @param other The object to compare. It can be of any class.
    /// @return False if it is the same class, true otherwise.
    klass->define_function("!=", { "other" }, [klass](lavi::lang::interpreter* interpreter) {
      if(interpreter->current_context->positional_params[0]->klass != lavi::lang::class_class) {
        return lavi::lang::api::to_object(interpreter, true);
      }

      return lavi::lang::api::to_object(
        interpreter,
        interpreter->current_context->positional_params[0]->as<std::shared_ptr<lavi::lang::klass>>() != interpreter->current_context->klass
      );
    });
  }

  auto inspect_function = klass->functions.find("inspect");

  if(inspect_function == klass->functions.end()) {
    /// @brief Get the name of the class.
    /// @return A String.
    klass->define_function("inspect", [klass](lavi::lang::interpreter* interpreter) {
      return lavi::lang::api::to_object(interpreter, klass->name);
    });
  }

  auto inspect_instance_function = klass->instance_functions.find("inspect");

  if(inspect_instance_function == klass->instance_functions.end()) {
    /// @brief Get the object as text for debugging.
    /// @return The result of to_string.
    klass->define_instance_function("inspect", [klass](lavi::lang::interpreter* interpreter) {
      auto object = interpreter->current_context->self;
      return lavi::lang::api::call(interpreter, "to_string", object);
    });
  }

  auto class_instance_function = klass->instance_functions.find("class");

  if(class_instance_function == klass->instance_functions.end()) {
    klass->define_instance_function("class", [](lavi::lang::interpreter* interpreter) {
      return lavi::lang::api::to_object(interpreter, interpreter->current_context->self->klass);
    });
  }

  auto present_instance_function = klass->instance_functions.find("present?");

  if(present_instance_function == klass->instance_functions.end()) {
    /// @brief Check if the object has a value.
    /// @return The opposite of empty?, when the class has it. Otherwise, false for false
    /// and null, and true for the others.
    klass->define_instance_function("present?", [klass](lavi::lang::interpreter* interpreter) {
      auto object = interpreter->current_context->self;

      // Default presence: objects that define empty? are present when not empty
      if(klass->instance_functions.find("empty?") != klass->instance_functions.end()) {
        auto empty = lavi::lang::api::call(interpreter, "empty?", object);
        return lavi::lang::api::to_object(interpreter, !lavi::lang::api::is_truthy(interpreter, empty));
      }

      // Otherwise, an object is present unless it is false or null
      return lavi::lang::api::to_object(interpreter, lavi::lang::api::is_truthy(interpreter, object));
    });
  }

  auto to_string_function = klass->functions.find("to_string");

  if(to_string_function == klass->functions.end()) {
    /// @brief Get the name of the class.
    /// @return A String.
    klass->define_function("to_string", [klass](lavi::lang::interpreter* interpreter) {
      return lavi::lang::api::to_object(interpreter, klass->name);
    });
  }

  auto name_function = klass->functions.find("name");

  if(name_function == klass->functions.end()) {
    /// @brief Get the name of the class.
    /// @return A String.
    klass->define_function("name", [klass](lavi::lang::interpreter* interpreter) {
      return lavi::lang::api::to_object(interpreter, klass->name);
    });
  }

  return klass;
}

std::shared_ptr<lavi::lang::klass> lavi::lang::klass::create_builtin(std::string_view name, std::source_location location)
{
  auto klass = create(name, location);
  klass->is_defined = true;
  builtin_classes.push_back(klass);
  return klass;
}

void lavi::lang::scope::define_function(
  std::string_view name,
  std::vector<std::string> params,
  lavi::lang::native_block block,
  std::source_location location
)
{
  functions[std::string(name)] = lavi::lang::function::create(name, std::move(params), std::move(block), location);
}

void lavi::lang::scope::define_function(
  std::string_view name,
  lavi::lang::native_block block,
  std::source_location location
)
{
  functions[std::string(name)] = lavi::lang::function::create(name, std::move(block), location);
}

void lavi::lang::klass::define_instance_function(
  std::string_view name,
  std::vector<std::string> params,
  lavi::lang::native_block block,
  std::source_location location
)
{
  instance_functions[std::string(name)] = lavi::lang::function::create(name, std::move(params), std::move(block), location);
}

void lavi::lang::klass::define_instance_function(
  std::string_view name,
  lavi::lang::native_block block,
  std::source_location location
)
{
  instance_functions[std::string(name)] = lavi::lang::function::create(name, std::move(block), location);
}
