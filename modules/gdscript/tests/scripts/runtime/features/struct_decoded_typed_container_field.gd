struct S:
	var xs: Array[int]
	var d: Dictionary[String, int]

func decoded():
	return bytes_to_var(var_to_bytes(S.new()))

func read(s: S) -> int:
	return s.xs.size() + s.d.size()

func test():
	print(read(S.new()))
	print(read(decoded()))
