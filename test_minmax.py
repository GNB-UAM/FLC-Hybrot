import sys
import pandas as pd
import matplotlib.pyplot as plt
import numpy as np




def plot_invariant(filename, th_lo_per, th_up_per, th_lo_per_lp=None, th_up_per_pd=None):
	
	start = 0
	end = -1
	dataset = pd.read_csv(filename, delimiter=' ', header=4)
	data = dataset.values

	first_interval = [x / 1000 for x in data[start:end,8]]
	second_interval = [x / 1000 for x in data[start:end,9]]



	# Convert to numpy arrays
	first_interval = np.array(first_interval)*1000
	second_interval = np.array(second_interval)*1000

	# Ignore zeros when calculating minimum
	first_nonzero = first_interval[first_interval != 0]
	second_nonzero = second_interval[second_interval != 0]

	# Calculate minimum and maximum
	first_min = np.min(first_nonzero)
	first_max = np.max(first_interval)

	second_min = np.min(second_nonzero)
	second_max = np.max(second_interval)

	# Apply -10% to minimum and +10% to maximum
	first_min_limit = first_min * 0.9
	first_max_limit = first_max * 1.1

	second_min_limit = second_min * 0.9
	second_max_limit = second_max * 1.1

	# Print results
	print(f"Period:  min = {first_min_limit:.4f} ms, max = {first_max_limit:.4f} ms")
	print(f"Interval: min = {second_min_limit:.4f} ms, max = {second_max_limit:.4f} ms")






	plt.figure(figsize=(8, 6))

	plt.scatter(first_interval, second_interval, s=10, alpha=0.6)

	plt.xlabel("First interval (ms)")
	plt.ylabel("Second interval (ms)")
	plt.title("Second interval vs First interval")

	plt.tight_layout()
	plt.show()




filename = "/home/gnb/Desktop/FLC-Hybrot/data/2026y_7m_7d/17h_39m_10s.txt"


file = open(filename, 'r')
line = file.readline()		# primera linea
second_line = file.readline() # segunda linea
file.close()

# Extraer los dos parametros de la segunda linea
# Formato esperado: "th_lo_per 0.40 th_up_per 0.70"
parts = second_line.split()
th_lo_per = float(parts[1])
th_up_per = float(parts[3])

try:
	th_lo_per_lp = float(parts[5])
	th_up_per_pd = float(parts[7])
except:
	th_lo_per_lp = None
	th_up_per_pd = None

print(th_lo_per_lp, th_up_per_pd)

line = line.strip('\n')
if line == "0":
	print("Single neuron experiment")
elif line == "1":
	print("Invariant experiment")
	plot_invariant(filename, th_lo_per, th_up_per, th_lo_per_lp, th_up_per_pd)
else:
	print("Unknown type of experiment.")
	sys.exit()