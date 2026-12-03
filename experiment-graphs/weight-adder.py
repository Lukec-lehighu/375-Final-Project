import random

MIN_WEIGHT = 1
MAX_WEIGHT = 100

INPUT_FILE = "Unweighted/soc-pokec-relationships.txt"
OUTPUT_FILE = "Weighted/weighted-" + INPUT_FILE.split('/')[1]

# load weights from file
lines = []
with open(INPUT_FILE, 'r') as f:
    for line in f.readlines():
        line = line.split("\n")[0]
        lines.append(line + "\t" + str(random.randint(MIN_WEIGHT, MAX_WEIGHT)) + "\n")
with open(OUTPUT_FILE, "w") as f:
    f.writelines(lines)