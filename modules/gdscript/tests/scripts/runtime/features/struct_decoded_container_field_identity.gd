struct S:
	var xs: Array[int]
	var ys: Array[int]?
	var d: Dictionary[String, int]

func decoded(s: S) -> Variant:
	return bytes_to_var(var_to_bytes(s))

func append_and_count(s: S) -> int:
	s.xs.append(6)
	s.d["b"] = 2
	return s.xs.size() + s.d.size()

func nullable_is_null(s: S) -> bool:
	return s.ys == null

func test():
	var s := S.new()
	s.xs = [5]
	s.d = { "a": 1 }
	var raw: Variant = decoded(s)
	print(append_and_count(raw))
	print(nullable_is_null(raw))
