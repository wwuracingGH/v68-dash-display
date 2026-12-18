import subprocess, math, struct, time

t_start = time.time()
t_now = int(time.time() * 10e5)
t_bytes = struct.pack("<Q", t_now)
subprocess.run(["cansend", "vcan0", "400#" + t_bytes.hex()], capture_output=False)
time.sleep(0.1)

for i in range(0, 4096):
    t = i / 128.0
    apps1 = int( math.sin(t) * 2048 + 2048)
    apps2 = int( math.cos(t) * 2048 + 2048)
    apps3 = int(-math.sin(t) * 2048 + 2048)
    apps4 = int(-math.cos(t) * 2048 + 2048)
    appsbytes = struct.pack("<HHHH", apps1, apps2, apps3, apps4)
    proc_str = ["cansend", "vcan0", "101#" + appsbytes.hex()]

    subprocess.run(proc_str, capture_output=False)
    time.sleep(0.0005)

print(f"end time: {time.time() - t_start:.2f}")
