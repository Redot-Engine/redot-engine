struct S:
	var xs: Array[int]
	var d: Dictionary[String, int]

func fill(s: S) -> void:
	s.xs.append(6)
	s.xs.append(7)
	s.d["a"] = 1
	print(s.xs, s.d)

func untyped() -> Variant:
	var bytes := var_to_bytes(S.new())
	# An empty Array[int] -> an empty untyped array of the same size.
	var typed := PackedByteArray([28, 0, 1, 0, 2, 0, 0, 0, 0, 0, 0, 0])
	var count := 0
	for i in range(bytes.size() - typed.size() + 1):
		if bytes.slice(i, i + typed.size()) == typed:
			bytes[i + 4] = 0
			count += 1
	print(count > 0)
	return bytes_to_var(bytes)

func test():
	var s := S.new()
	print(s.xs.is_typed(), s.d.is_typed())
	fill(s)
	var decoded: S = bytes_to_var(var_to_bytes(S.new()))
	fill(decoded)
	print(decoded.xs, decoded.d)
	var converted: S = untyped()
	fill(converted)
	print(converted.xs)
