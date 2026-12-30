void create_plant_class()
{
  auto plant_class = std::make_shared<lavi::lang::klass>("Plant");

  add_shared<float>(plant_class);
}
