trait Damageable extends Node:
	pass

func return_variant_as_damageable(value: Variant) -> Damageable:
	return value

func return_node_as_damageable(value: Node) -> Damageable:
	return value

func test():
	var node := Node.new()
	print(return_variant_as_damageable(node) == null)
	print(return_variant_as_damageable(4) == null)
	print(return_node_as_damageable(node) == null)
	node.free()
