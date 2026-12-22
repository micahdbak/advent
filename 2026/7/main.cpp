#include <array>
#include <vector>
#include <utility>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>

using Coord = std::array<int64_t, 2>;
using Term = std::pair<double, size_t>;

std::pair<std::string, std::string> parse_between(std::string_view sv) {
	// sv is of the form "A and B"
	size_t a_len = sv.find(' ');
	if (a_len == std::string_view::npos)
		throw std::runtime_error("Malformed between");

	std::string first = std::string(sv.substr(0, a_len));
	constexpr std::string_view filler = " and ";
	std::string second = std::string(sv.substr(a_len + filler.size()));

	return std::pair<std::string, std::string>(first, second);
};

Coord parse_coord(std::string_view sv) {
	Coord coord;

	// sv is of the form "cx,cy"
	size_t delim = sv.find(',');
	if (delim == std::string_view::npos)
		throw std::runtime_error("Expected coordinate");

	std::string_view x = sv.substr(0, delim);
	if (x[0] == '+')
		x = x.substr(1);

	std::string_view y = sv.substr(delim + 1);
	if (y[0] == '+')
		y = y.substr(1);

	auto res = std::from_chars(x.data(), x.data() + x.size(), coord[0]);
	if (res.ec != std::errc{})
		throw std::runtime_error("Expected some kind of number");

	res = std::from_chars(y.data(), y.data() + y.size(), coord[1]);
	if (res.ec != std::errc{})
		throw std::runtime_error("Expected some kind of number");

	return coord;
}

std::pair<std::string, Coord> parse_offset(std::string_view sv) {
	// sv is of the form "cx,cy from A"
	size_t coord_len = sv.find(' ');
	if (coord_len == std::string_view::npos)
		throw std::runtime_error("Malformed from");

	auto diff = parse_coord(sv.substr(0, coord_len));
	constexpr std::string_view filler = " from ";
	std::string src = std::string(sv.substr(coord_len + filler.size()));

	return std::pair<std::string, Coord>(src, diff);
}

int main() {
	std::ifstream input("input.txt");
	if (!input) {
		std::cerr << "Need input.txt" << std::endl;
		std::exit(1);
	}

	std::vector<std::pair<std::vector<Term>, Coord>> eqs;
	std::unordered_map<std::string, uint64_t> vars;

	std::string line;
	while (std::getline(input, line)) {
		try {
			std::string_view sv(line);

			size_t key_len = sv.find(' ');
			if (key_len == std::string_view::npos)
				throw std::runtime_error("Can't read key");

			std::string key(sv.substr(0, key_len));
			vars.try_emplace(key, vars.size());

			// skip past the " is " part
			sv = sv.substr(key_len + 4);

			std::vector<Term> terms;
			Coord coord{0, 0};

			constexpr std::string_view between = "between";
			constexpr std::string_view at = "at";

			if (sv.compare(0, between.size(), between) == 0) {
				auto [first, second] = parse_between(sv.substr(between.size() + 1));
				vars.try_emplace(first, vars.size());
				vars.try_emplace(second, vars.size());

				// A + B = 2C => A + B - 2C = 0
				terms.push_back(Term(1.0, vars.at(first)));
				terms.push_back(Term(1.0, vars.at(second)));
				terms.push_back(Term(-2.0, vars.at(key)));
				// coord is initialized as zero
			} else if (sv.compare(0, at.size(), at) == 0) {
				terms.push_back(Term(1.0, vars.at(key)));
				coord = parse_coord(sv.substr(at.size() + 1));
			} else {
				auto [src, diff] = parse_offset(sv);
				vars.try_emplace(src, vars.size());

				// A - B = diff
				terms.push_back(Term(1.0, vars.at(key)));
				terms.push_back(Term(-1.0, vars.at(src)));
				coord = diff;
			}

			eqs.push_back(std::pair<std::vector<Term>, Coord>(terms, coord));
		} catch (const std::exception& e) {
			std::cerr << "Bad line \"" << line << "\": " << e.what() << std::endl;
			std::exit(1);
		}
	}

	size_t rows = eqs.size();
	size_t cols = vars.size() + 2;
	size_t xcol = cols - 2;
	size_t ycol = cols - 1;
	std::vector<std::vector<double>> matrix(rows, std::vector<double>(cols));

	// populate the matrix
	for (size_t row = 0; row < rows; row++) {
		const auto& [terms, coord] = eqs[row];

		for (const auto& [coeff, var] : terms)
			matrix[row][var] = coeff;

		matrix[row][xcol] = coord[0];
		matrix[row][ycol] = coord[1];
	}

	// matrix -> RREF
	std::vector<std::pair<size_t, size_t>> diags;
	for (size_t col = 0; col < vars.size(); col++) {
		// find a pivot row
		size_t pivot_row = rows;
		for (size_t i = diags.size(); i < rows; i++) {
			if (matrix[i][col] == 0.0)
				continue;

			pivot_row = i;

			// prefer a row where the pivot is 1.0
			if (matrix[i][col] == 1.0)
				break;
		}

		// free variable
		if (pivot_row == rows)
			continue;

		// move the pivot row upwards
		if (pivot_row != diags.size())
			std::swap(matrix[diags.size()], matrix[pivot_row]);

		pivot_row = diags.size();
		diags.push_back(std::pair<size_t, size_t>(pivot_row, col));

		if (matrix[pivot_row][col] != 1.0) {
			for (size_t norm_col = col + 1; norm_col < cols; norm_col++)
				matrix[pivot_row][norm_col] /= matrix[pivot_row][col];

			matrix[pivot_row][col] = 1.0;
		}

		// eliminate downwards
		for (size_t row = pivot_row + 1; row < rows; row++) {
			double coeff = matrix[row][col] / matrix[pivot_row][col];
			if (coeff == 0.0)
				continue;

			matrix[row][col] = 0.0;

			for (size_t elim_col = col + 1; elim_col < cols; elim_col++)
				matrix[row][elim_col] -= coeff * matrix[pivot_row][elim_col];
		}
	}

	std::vector<double>* shovel_row = nullptr;
	std::vector<double>* x_row = nullptr;

	// eliminate variables upwards
	for (const auto& [pivot_row, pivot_col] : diags) {
		for (size_t row = pivot_row; row-- > 0;) {
			double coeff = matrix[row][pivot_col];
			if (coeff == 0.0)
				continue;

			for (size_t col = pivot_col; col < cols; col++)
				matrix[row][col] -= coeff * matrix[pivot_row][col];

			matrix[row][pivot_col] = 0.0;
		}

		if (pivot_col == vars["SHOVEL"])
			shovel_row = &matrix[pivot_row];
		else if (pivot_col == vars["X"])
			x_row = &matrix[pivot_row];
	}

	// -- part 1 output --

	if (shovel_row == nullptr) {
		std::cerr << "PART 1: SHOVEL not resolved" << std::endl;
		std::exit(1);
	}

	size_t num_elems = 0;
	for (size_t col = 0; col < vars.size(); col++)
		if ((*shovel_row)[col] != 0.0)
			num_elems++;

	if (num_elems != 1) {
		std::cerr << "PART 1: SHOVEL not uniquely solved" << std::endl;
		std::exit(1);
	}

	std::cout << "PART 1: SHOVEL is at " << (*shovel_row)[xcol] << "," << (*shovel_row)[ycol] << std::endl;

	// -- part 2 output --

	if (x_row == nullptr) {
		std::cerr << "PART 2: X not resolved" << std::endl;
		std::exit(1);
	}

	num_elems = 0;
	for (size_t col = 0; col < vars.size(); col++)
		if ((*x_row)[col] != 0.0)
			num_elems++;

	if (num_elems != 1) {
		std::cerr << "PART 2: X not uniquely solved" << std::endl;
		std::exit(1);
	}

	std::cout << "PART 2: X is at " << (*x_row)[xcol] << "," << (*x_row)[ycol] << std::endl;

	return 0;
}
