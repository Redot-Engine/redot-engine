struct S:
	var xs: Array[int]

func spoofed() -> Variant:
	var s := S.new()
	s.xs = [5]
	var bytes := var_to_bytes(s)
	# Element type INT, count 1, element INT 5 -> element type NIL (untyped), element BOOL.
	var pattern := PackedByteArray([2, 0, 0, 0, 1, 0, 0, 0, 2, 0, 0, 0, 5, 0, 0, 0])
	for i in range(bytes.size() - pattern.size() + 1):
		if bytes.slice(i, i + pattern.size()) == pattern:
			bytes[i] = 0
			bytes[i + 8] = 1
			break
	return bytes_to_var(bytes)

func first_type(s: S) -> int:
	return typeof(s.xs[0]) if s.xs.size() else -1

func test():
	var raw: Variant = spoofed()
	print(typeof(raw.xs[0]) == TYPE_BOOL)
	print(first_type(raw) != TYPE_BOOL)
