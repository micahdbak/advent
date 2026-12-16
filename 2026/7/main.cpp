#include <charconv>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <string_view>
#include <type_traits>
#include <variant>
#include <array>
#include <unordered_map>
#include <stdexcept>
#include <cstdint>

constexpr std::string_view BETWEEN = "between";
constexpr std::string_view BETWEEN_FILLER = " and ";
constexpr std::string_view AT = "at";
constexpr std::string_view OFFSET_FILLER = " from ";
constexpr std::string_view SHOVEL = "SHOVEL";
constexpr std::string_view X = "X";

using Coord = std::array<int64_t, 2>;

Coord parse_coord(std::string_view sv) {
	Coord coord;

	// sv is of the form "cx,cy"
	std::size_t delim = sv.find_first_of(",");
	if (delim == std::string_view::npos)
		throw std::runtime_error("Expected coordinate");

	bool has_sign = sv[0] == '-' || sv[0] == '+';
	auto res = std::from_chars(sv.data() + (has_sign ? 1 : 0), sv.data() + delim, coord[0]);
	if (res.ec != std::errc{})
		throw std::runtime_error("Expected some kind of number");
	coord[0] *= has_sign && sv[0] == '-' ? -1 : 1;

	has_sign = sv[delim + 1]  == '-' || sv[delim + 1] == '+';
	res = std::from_chars(sv.data() + delim + 1 + (has_sign ? 1 : 0), sv.data() + sv.size(), coord[1]);
	if (res.ec != std::errc{})
		throw std::runtime_error("Expected some kind of number");
	coord[1] *= has_sign && sv[delim + 1] == '-' ? -1 : 1;

	return coord;
}

struct Offset {
	explicit Offset(std::string_view sv) {
		// sv is of the form "cx,cy from A"
		std::size_t coord_len = sv.find_first_of(" ");
		if (coord_len == std::string_view::npos)
			throw std::runtime_error("Malformed from");

		offset = parse_coord(sv.substr(0, coord_len));
		src = sv.substr(coord_len + OFFSET_FILLER.size());
	}

	Coord offset;
	std::string src;
};

struct Between {
	explicit Between(std::string_view sv) {
		// sv is of the form "A and B"
		std::size_t a_len = sv.find_first_of(" ");
		if (a_len == std::string_view::npos)
			throw std::runtime_error("Malformed between");

		first = sv.substr(0, a_len);
		second = sv.substr(a_len + BETWEEN_FILLER.size());
	}

	std::string first;
	std::string second;
};

using Dependency = std::variant<Offset, Between>;

Coord resolve_coord(
	const std::unordered_map<std::string, Dependency>& deps,
	std::unordered_map<std::string, Coord>& coords,
	const std::string& key
) {
	auto coords_it = coords.find(key);
	if (coords_it != coords.end()) {
		return coords_it->second;
	}

	auto deps_it = deps.find(key);
	if (deps_it == deps.end()) {
		std::cerr << "Missing dependency from " << key << std::endl;
		std::exit(1);
	}

	Coord res;

	std::visit([&deps, &coords, &res](const auto& dep) {
		using T = std::decay_t<decltype(dep)>;

		if constexpr (std::is_same_v<T, Offset>) {
			res = resolve_coord(deps, coords, dep.src);
			res[0] += dep.offset[0];
			res[1] += dep.offset[1];
		} else if constexpr (std::is_same_v<T, Between>) {
			Coord a = resolve_coord(deps, coords, dep.first);
			Coord b = resolve_coord(deps, coords, dep.second);
			res[0] = (a[0] + b[0]) / 2;
			res[1] = (a[1] + b[1]) / 2;
		}
	}, deps_it->second);

	coords[key] = res;
	return res;
}

int main() {
	std::filesystem::path input_path = "input.txt";
	std::ifstream input(input_path);

	if (!input) {
		std::cout << "Need input.txt" << std::endl;
		std::exit(1);
	}

	std::unordered_map<std::string, Dependency> deps;
	std::unordered_map<std::string, Coord> coords;

	std::string line;
	while (std::getline(input, line)) {
		try {
			std::string_view sv(line);

			std::size_t key_len = sv.find_first_of(" ");
			if (key_len == std::string_view::npos)
				throw std::runtime_error("Can't read key");

			std::string key(sv.substr(0, key_len));

			// skip past the " is " part
			sv = sv.substr(key_len + 4);

			if (sv.compare(0, BETWEEN.size(), BETWEEN) == 0) {
				deps.emplace(key, Between(sv.substr(BETWEEN.size() + 1)));
			} else if (sv.compare(0, AT.size(), AT) == 0) {
				coords.emplace(key, parse_coord(sv.substr(AT.size() + 1)));
			} else {
				deps.emplace(key, Offset(sv));
			}
		} catch (const std::exception& e) {
			std::cerr << "Bad line \"" << line << "\": " << e.what() << std::endl;
			std::exit(1);
		}
	}

	Coord coord = resolve_coord(deps, coords, std::string(SHOVEL));
	std::cout << "PART 1: " << SHOVEL << " is at " << coord[0] << "," << coord[1] << std::endl;

	coord = resolve_coord(deps, coords, std::string(X));
	std::cout << "PART 2: " << X << " is at " << coord[0] << "," << coord[1] << std::endl;

	return 0;
}
