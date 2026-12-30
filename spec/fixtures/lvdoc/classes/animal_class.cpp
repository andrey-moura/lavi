// Read by lvdoc_spec.lv. It is never compiled.
#define ADD_SOUND(name) \
  animal_class->instance_functions[#name] = create_function(#name);

void create_animal_class()
{
  lavi::lang::animal_class = lavi::lang::klass::create_builtin("Animal");

  /// @brief Get the name, such as "Zoé" or C:\.
  /// @return A String.
  lavi::lang::animal_class->instance_functions["name"] = create_function("name");

  /// @brief Get an item.
  lavi::lang::animal_class->functions["[]"] = create_function("[]");

  /// @brief Count the animals.
  lavi::lang::animal_class->define_function("count", { "kind" }, block);

  /// @brief Run.
  lavi::lang::animal_class->define_instance_function("run", block);

  lavi::lang::animal_class->define_function("undocumented", block);

  auto add_predicate = [](const char* name) {
    lavi::lang::animal_class->instance_functions[name] = create_function(name);
  };

  /// @brief Check if it is a cat.
  add_predicate("cat?");

  /// @brief Meow.
  ADD_SOUND(meow);

  lavi::lang::add_shared<lavi::lang::int_t>(lavi::lang::animal_class);
}
