#include <iostream>
#include <fstream>
#include <charconv>
#include <string>
#include <string_view>
#include <algorithm>

char which_in_src(const std::string& src, size_t i) {
	if (i < src.size())
		return i;

	while (i >= src.size()) {
		size_t j = i - src.size();
		size_t which_n = 1;
		size_t cur_end = 1;

		// find which n j is within, according to:
		// 122333444455555...
		//        j  e
		while (cur_end <= j)
			cur_end += ++which_n;

		// offset within the which_n length suffix (reversed)
		size_t offset = j - (cur_end - which_n);
		// Nth character is preceeded by N-1 chars; reverse offset needs +1
		i = which_n - 1 + which_n - offset - 1;
	}

	return src[i];
}

int main() {
	std::ifstream input("input.txt");
	if (!input) {
		std::cerr << "Need input.txt\n";
		return 1;
	}

	std::string src;
	if (std::getline(input, src))
		src = src.substr(src.rfind(' ') + 1);
	
	size_t password_start = 0;
	size_t password_length = 0;

	std::string line;
	if (std::getline(input, line)) {
		line = line.substr(line.rfind(' ') + 1);
		std::from_chars(line.data(), line.data() + line.size(), password_start);
	}

	if (std::getline(input, line)) {
		line = line.substr(line.rfind(' ') + 1);
		std::from_chars(line.data(), line.data() + line.size(), password_length);
	}

	if (src.empty() || !password_start || !password_length) {
		std::cerr << "Problem reading input.txt\n";
		return 1;
	}

	std::string password;

	// --- part 1 ---

	for (size_t i = password_start - 1; i < password_start + password_length - 1; i++) {
		char c = which_in_src(src, i);
		password += c;
	}

	std::cout << "PART 1: " << password << std::endl;

	// --- part 2 ---

	password = "";
	password_start += 100000000000000;

	for (size_t i = password_start - 1; i < password_start + password_length - 1; i++) {
		char c = which_in_src(src, i);
		password += c;
	}

	std::cout << "PART 2: " << password << std::endl;

	return 0;
}
