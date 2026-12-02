#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

enum Colour { R, O, Y, G, B, V, COLOUR_NUM };

int part1(std::ifstream& input) {
	int total_distance = 0;
	Colour current = R;

	for (char c; input.get(c);) {
		Colour next;

		switch (c) {
		case 'r': next = R; break;
		case 'o': next = O; break;
		case 'y': next = Y; break;
		case 'g': next = G; break;
		case 'b': next = B; break;
		case 'v': next = V; break;
		default:
			  next = COLOUR_NUM;
			  break;
		}

		// probably end of file
		if (next == COLOUR_NUM) {
			break;
		}

		int distance = next - current;

		if (distance <= 0) {
			distance += COLOUR_NUM;
		}

		total_distance += distance;
		current = next;
	}

	std::cout << "Distance travelled: " << total_distance << std::endl;
	return 0;
}

int part2(std::ifstream& input) {
	int counts[COLOUR_NUM] = {};

	for (char c; input.get(c);) {
		Colour next;

		switch (c) {
		case 'r': next = R; break;
		case 'o': next = O; break;
		case 'y': next = Y; break;
		case 'g': next = G; break;
		case 'b': next = B; break;
		case 'v': next = V; break;
		default:
			  next = COLOUR_NUM;
			  break;
		}

		if (next == COLOUR_NUM) {
			break;
		}

		counts[static_cast<int>(next)]++;
	}

	// start on red; so red is the best colour to start with
	int total_distance = counts[0] * COLOUR_NUM;
	int current = R;

	// --i: exclude zero
	for (std::size_t next = COLOUR_NUM; --next > 0;) {
		if (counts[next] == 0) {
			continue;
		}

		int distance = next - current;
		if (distance <= 0) {
			distance += COLOUR_NUM;
		}

		total_distance += distance + (counts[next] - 1) * COLOUR_NUM;
		current = next;
	}

	std::cout << "Distance travelled: " << total_distance << std::endl;
	return 0;
}

int main(void) {
	std::filesystem::path input_path = "input.txt";
	std::ifstream input(input_path);

	if (!input) {
		std::cout << "Need input.txt" << std::endl;
		return 1;
	}

	return true ? part2(input) : part1(input);
}
