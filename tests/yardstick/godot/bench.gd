# The Yardstick's measured cards in Godot: the same scenes and counts as
# tools/yardstick.cpp. Run: godot --headless --path . --fixed-fps 60 --script bench.gd -- <card>
extends SceneTree

var card := ""
var frame := 0
var t0 := 0
var total := 0.0
var worst := 0.0
var last := 0
var watch: Node3D
var rng := RandomNumberGenerator.new()
var tops := {}
var ends := []
const LENGTHS := [5, 10, 20, 50, 100]

func say(value: float, unit: String, detail: String) -> void:
	var engine := "godot-" + str(ProjectSettings.get_setting("physics/3d/physics_engine"))
	print(JSON.stringify({"engine": engine, "card": card, "value": snappedf(value, 0.0001), "unit": unit, "detail": detail}))

func body(at: Vector3, half: Vector3, mass: float, sphere := false) -> Node3D:
	var b: Node3D = RigidBody3D.new() if mass > 0 else StaticBody3D.new()
	if mass > 0: b.mass = mass
	var cs := CollisionShape3D.new()
	if sphere:
		var s := SphereShape3D.new(); s.radius = half.x; cs.shape = s
	else:
		var s := BoxShape3D.new(); s.size = half * 2; cs.shape = s
	b.add_child(cs)
	b.position = at
	root.add_child(b)
	return b

func ground() -> void:
	var g := StaticBody3D.new()
	var cs := CollisionShape3D.new()
	cs.shape = WorldBoundaryShape3D.new()
	g.add_child(cs)
	root.add_child(g)

func _initialize() -> void:
	var args := OS.get_cmdline_user_args()
	card = args[0] if args.size() > 0 else "K01"
	rng.seed = 7
	match card:
		"K01":
			var t := Time.get_ticks_usec()
			var s = 0
			for i in range(1, 1000001):
				s += i
			say((Time.get_ticks_usec() - t) / 1000.0, "ms", "sum right" if s == 500000500000 else "WRONG SUM")
			quit()
		"K12":
			var src := ""
			for i in 5000:
				src += "func f%d(x):\n\treturn x * %d + 1\n" % [i, i]
			src += "func check():\n\treturn f4999(2)\n"
			var t := Time.get_ticks_usec()
			var gd := GDScript.new()
			gd.source_code = src
			gd.reload()
			var o = gd.new()
			var c = o.check()
			say((Time.get_ticks_usec() - t) / 1000.0, "ms", "10000 lines, ran" if c == 9999 else "FAILED")
			quit()
		"I01":
			ground()
			for h in range(2, 21):
				for i in h:
					tops[h] = body(Vector3(h * 3.0, 0.5 + i, 0), Vector3(0.5, 0.5, 0.5), 1)
		"I02":
			ground()
			for i in 2000:
				var x := i % 20; var z := (i / 20) % 20; var y := i / 400
				body(Vector3(x * 0.6 - 6 + rng.randf() * 0.05, 2 + y * 0.6, z * 0.6 - 6), Vector3(0.25, 0.25, 0.25), 1)
		"I03":
			body(Vector3(10, 0, 0), Vector3(0.05, 2, 2), 0)
			var b: RigidBody3D = body(Vector3.ZERO, Vector3(0.05, 0.05, 0.05), 1, true)
			b.gravity_scale = 0
			b.continuous_cd = true
			b.linear_velocity = Vector3(500, 0, 0)
			watch = b
		"I04":
			pass  # built on the first physics frame, once the root is in the tree
		"I13":
			rng.seed = 3
			for i in 1000:
				body(Vector3(rng.randf() * 100 - 50, rng.randf() * 20, rng.randf() * 100 - 50), Vector3(0.5, 0.5, 0.5), 0)
		_:
			push_error("no card " + card); quit(1)

func _physics_process(_delta: float) -> bool:
	frame += 1
	var now := Time.get_ticks_usec()
	if frame > 1:
		var ms := (now - last) / 1000.0
		total += ms; worst = maxf(worst, ms)
	last = now
	match card:
		"I01":
			if frame == 600:
				var tallest := 0
				var fell := []
				for h in range(2, 21):
					var p: Vector3 = tops[h].position
					if absf(p.x - h * 3.0) < 0.1 and absf(p.z) < 0.1 and absf(p.y - (h - 0.5)) < 0.1: tallest = maxi(tallest, h)
					else: fell.append(str(h))
				say(tallest, "boxes", "fell: " + (" ".join(fell) if fell.size() else "none")); quit()
		"I02":
			if frame == 301:
				say(total / 300, "ms", "mean %.2f ms, worst %.2f ms per frame (%d ticks/s)" % [total / 300, worst, Engine.physics_ticks_per_second]); quit()
		"I03":
			if frame == 30:
				var x := watch.position.x
				say(1 if x < 10 else 0, "stopped", "ball ended at x = %.2f m (the wall is at 10 m)" % x); quit()
		"I04":
			if frame == 1:
				chain()
			if frame == 301:
				var longest := 0
				var d := []
				for c in 5:
					var p: Vector3 = ends[c].position - Vector3(0, 0, c * 2.0)
					var stretch: float = (p.length() + 0.05) / (LENGTHS[c] * 0.1) - 1
					if stretch < 0.1: longest = maxi(longest, LENGTHS[c])
					d.append("%d: %+.0f%%" % [LENGTHS[c], stretch * 100])
				say(longest, "links", ", ".join(d)); quit()
		"I13":
			if frame == 3:
				var space := root.world_3d.direct_space_state
				var hits := 0
				var t := Time.get_ticks_usec()
				for i in 10000:
					var o := Vector3(rng.randf() * 100 - 50, 10, rng.randf() * 100 - 50)
					var d := Vector3(rng.randf() - 0.5, rng.randf() - 0.5, rng.randf() - 0.5).normalized()
					if not space.intersect_ray(PhysicsRayQueryParameters3D.create(o, o + d * 100)).is_empty(): hits += 1
				say((Time.get_ticks_usec() - t) / 1000.0, "ms", "%d of 10000 hit" % hits); quit()
	return false

func chain() -> void:
	for c in 5:
		var z := c * 2.0
		var prev: Node3D = body(Vector3(0, 0, z), Vector3(0.04, 0.04, 0.04), 0, true)  # the pin
		for i in LENGTHS[c]:
			var b := body(Vector3(0.1 * (i + 1), 0, z), Vector3(0.04, 0.04, 0.04), 0.1, true)
			var j := PinJoint3D.new()
			j.position = Vector3(0.1 * (i + 1) - 0.05, 0, z)
			root.add_child(j)
			j.node_a = prev.get_path()
			j.node_b = b.get_path()
			prev = b
		ends.append(prev)
