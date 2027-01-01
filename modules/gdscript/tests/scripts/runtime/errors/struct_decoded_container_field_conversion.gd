struct S:
	var xs: Array[int]

func read(s: S) -> int:
	return s.xs.size()

func test():
	var bytes := var_to_bytes(S.new())
	var typed := PackedByteArray([28, 0, 1, 0, 2, 0, 0, 0, 0, 0, 0, 0])
	for i in range(bytes.size() - typed.size(), -1, -1):
		if bytes.slice(i, i + typed.size()) == typed:
			# Replace the value with an untyped array holding an empty dictionary.
			bytes = bytes.slice(0, i) + var_to_bytes([{}]) + bytes.slice(i + typed.size())
			break
	print(read(bytes_to_var(bytes)))
