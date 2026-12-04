#include <filesystem>
#include <fstream>
#include <iostream>

#define PART2

int main(void) {
	std::filesystem::path input_path = "input.txt";
	std::ifstream input(input_path);

	if (!input) {
		std::cout << "Needs input.txt" << std::endl;
		return 1;
	}

	// trees[row][col]
	std::vector<std::vector<bool>> trees;
	std::size_t row = 0, col = 0;
	trees.push_back(std::vector<bool>{});
	std::vector<std::pair<int, int>> tree_coords;

	for (char c; input.get(c);) {
		if (c == '\n') {
			trees.push_back(std::vector<bool>{});
			row++;
			col = 0;
			continue;
		}

		if (c == '#') {
			trees[row].push_back(true);
			tree_coords.push_back(std::pair<int, int>(row, col));
		} else {
			trees[row].push_back(false);
		}

		col++;
	}

	std::size_t total_rows = row;
	std::size_t square_count = 0;

	for (std::size_t i = 0; i < tree_coords.size(); i++) {
		for (std::size_t j = i + 1; j < tree_coords.size(); j++) {
			// i was inserted into tree_coords before j, so:
			// i_row <= j_row; but not i_col < j_col
			std::size_t i_row = tree_coords[i].first;
			std::size_t i_col = tree_coords[i].second;
			std::size_t j_row = tree_coords[j].first;
			std::size_t j_col = tree_coords[j].second;

			#ifndef PART2
			if (i_row < j_row) {
				// can't be rotated
				continue;
			}
			#endif

			if (i_col >= j_col) {
				// if i_col == j_col: this is a right edge; skip
				// if i_col > j_col: we will count these swapped
				//   on a different pass; skip
				continue;
			}

			// treat i, j as top edge: how much is i shifted?
			std::size_t rot_shift = j_row - i_row;
			if (i_col < rot_shift) {
				// clips left side of map
				continue;
			}

			std::size_t origin_row = i_row;
			std::size_t origin_col = i_col - rot_shift;
			std::size_t square_size = j_col - origin_col;
			if (origin_row + square_size >= total_rows) {
				// clips bottom side of map
				continue;
			}

			if (trees[origin_row + square_size - rot_shift][origin_col] &&
			    trees[origin_row + square_size][origin_col + square_size - rot_shift]) {
				square_count++;
			}
		}
	}

	std::cout << "There are " << square_count << " squares." << std::endl;
	return 0;
}
