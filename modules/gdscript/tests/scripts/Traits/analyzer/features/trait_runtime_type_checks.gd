extends Node

trait Damageable extends Node:
	func take_damage() -> void:
		pass

trait EnemyDamageable extends Node:
	uses Damageable

class Enemy extends Node:
	uses EnemyDamageable

	func get_damageable() -> Damageable:
		return self

class EliteEnemy extends Enemy:
	pass

class Owner extends Node:
	@export var targets: Array[Damageable] = []

trait UnconstrainedDamageable:
	func take_damage() -> void:
		print("damaged")

class UnconstrainedEnemy extends Node2D:
	uses UnconstrainedDamageable

func can_use_unconstrained_trait_from_node_2d(parent_typed: Node2D) -> bool:
	return parent_typed is UnconstrainedDamageable and (parent_typed as UnconstrainedDamageable) != null

func can_downcast_unconstrained_trait_to_node_2d(trait_typed: UnconstrainedDamageable) -> bool:
	return trait_typed is Node2D and (trait_typed as Node2D) != null

func accept_damageable(_value: Damageable) -> void:
	print("accepted")

func null_damageable() -> Damageable:
	return null

func return_damageable(value: Variant) -> Damageable:
	return value

func return_node_as_damageable(value: Node) -> Damageable:
	return value

func test() -> void:
	var empty_typed: Array[Damageable] = []
	Utils.check(empty_typed.get_typed_builtin() == TYPE_OBJECT)
	Utils.check(str_to_var(var_to_str(empty_typed)) is Array[Damageable])
	var empty_dictionary: Dictionary[Damageable, Damageable] = {}
	Utils.check(str_to_var(var_to_str(empty_dictionary)) is Dictionary[Damageable, Damageable])

	var value: Node = Enemy.new()
	var damageable := value as Damageable
	print(damageable != null)
	print(value is Damageable)
	var other := Enemy.new()
	accept_damageable(other)
	accept_damageable(damageable)
	accept_damageable(null)
	var base_node: Node = damageable
	print(base_node == value)
	var empty: Damageable = null
	print(empty == null)
	print(null_damageable() == null)
	other.free()
	value.free()

	var elite := EliteEnemy.new()
	Utils.check(elite.get_damageable() == elite)
	Utils.check(return_damageable(elite) == elite)
	Utils.check(return_node_as_damageable(elite) == elite)
	Utils.check(return_damageable(null) == null)
	elite.free()

	var implementation := UnconstrainedEnemy.new()
	var parent_typed: Node2D = implementation
	print(can_use_unconstrained_trait_from_node_2d(implementation))
	var unconstrained := parent_typed as UnconstrainedDamageable
	print(unconstrained != null)
	unconstrained.take_damage()
	print(parent_typed is UnconstrainedDamageable)

	var plain_node := Node2D.new()
	print((plain_node as UnconstrainedDamageable) == null)
	print(plain_node is UnconstrainedDamageable)

	var trait_typed: UnconstrainedDamageable = implementation
	print(can_downcast_unconstrained_trait_to_node_2d(trait_typed))
	var downcast := trait_typed as Node2D
	print(downcast == implementation)
	print(trait_typed is Node2D)
	implementation.free()
	plain_node.free()
