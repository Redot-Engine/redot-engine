struct S:
	var nodes: Array[Node]
	var resources: Array[Resource]
	var by_name: Dictionary[String, Node]
	var by_id: Dictionary[int, Resource]

func read(s: S) -> void:
	print(s.nodes.get_typed_class_name(), " ", s.resources.get_typed_class_name())
	print(s.by_name.get_typed_value_class_name(), " ", s.by_id.get_typed_value_class_name())
	s.resources.append(Resource.new())
	print(s.nodes.size(), " ", s.resources.size())

func test():
	@warning_ignore("unsafe_call_argument")
	read(bytes_to_var(var_to_bytes(S.new())))
