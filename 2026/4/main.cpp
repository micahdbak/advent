#include <cstdlib>
#include <iostream>
#include <filesystem>
#include <fstream>
#include <string>

#define PART2

int solve_barcode(std::string& str) {
	std::size_t first = str.find_first_not_of('?');
	std::size_t last = str.find_last_not_of('?');

	if (first == std::string::npos || last == std::string::npos) {
		// 1 or more '?' and nothing legible:
		// only one instruction needed
		return str.size() > 0 ? 1 : 0;
	}

	// constrained problem: least instructions for string like:
	// b???r (with no leading or trailing '?'s)

	std::string_view sv = std::string_view(str).substr(first, last - first + 1);
	std::size_t min_length = 0;

	for (std::size_t len = 1; len < sv.size(); len++) {
		bool found = true;
		std::size_t windows = (sv.size() + len - 1) / len;

		for (std::size_t i = 0; i < len; i++) {
			char c = '?';

			for (std::size_t w = 0; w < windows; w++) {
				if (w * len + i >= sv.size())
					break;

				if (sv[w * len + i] == '?')
					continue;

				if (c == '?') {
					c = sv[w * len + i];
					continue;
				}

				if (c != sv[w * len + i]) {
					found = false;
					break;
				}
			}

			// early exit
			if (!found)
				break;
		}

		if (found)
			return len;
	}

	// no smaller size found; can just explicitly fill all slots
	return sv.size();
}

int main() {
	std::filesystem::path input_path = "input.txt";
	std::ifstream input(input_path);

	if (!input) {
		std::cout << "Need input.txt" << std::endl;
		std::exit(1);
	}

	std::string str;
#ifndef PART2
	int count = 0;

	while (std::getline(input, str))
		count += solve_barcode(str);
	}

	std::cout << count << std::endl;
#else
	std::string line;
	while (std::getline(input, line))
		str += line;
	
	std::cout << solve_barcode(str) << std::endl;
#endif

	std::exit(0);
}
