struct Vec2:
	var x: int
	var y: int

struct Vec3:
	var x: String
	var y: int

var member: Vec2

func spoof():
	var hex := var_to_bytes(Vec3.new("AAAA", 0)).hex_encode()
	return bytes_to_var(hex.replace("Vec3".to_utf8_buffer().hex_encode(), "Vec2".to_utf8_buffer().hex_encode()).hex_decode())

func param(p: Vec2) -> int:
	return p.x + 1

func subtest_param():
	print(param.call(spoof()))

func subtest_local():
	var p: Vec2 = spoof()
	print(p.x + 1)

func subtest_array():
	var a: Array[Vec2] = []
	a.append(spoof())
	print(a[0].x + 1)

func subtest_member():
	member = spoof()
	print(member.x + 1)

func test():
	print(spoof().x)
	subtest_param()
	subtest_local()
	subtest_array()
	subtest_member()
	print(param(Vec2.new(41, 0)))
