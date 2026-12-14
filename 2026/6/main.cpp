#include <charconv>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <queue>
#include <unordered_map>
#include <unordered_set>
#include <vector>

int main() {
	std::filesystem::path input_path = "input.txt";
	std::ifstream input(input_path);

	if (!input) {
		std::cout << "Need input.txt" << std::endl;
		std::exit(1);
	}

	std::unordered_map<uint64_t, std::vector<uint64_t>> adj_list{};

	std::string line;
	while (std::getline(input, line)) {
		std::size_t delim = line.find_first_of("-");
		if (delim == std::string::npos)
			continue;

		std::string_view sv(line);

		uint64_t src = 0;
		auto res = std::from_chars(sv.data(), sv.data() + delim, src);
		if (res.ec != std::errc{})
			continue;

		delim++; // first char after the '-'
		bool stop = false;
		do {
			std::size_t next_delim = sv.find_first_of(",", delim);
			if (next_delim == std::string::npos) {
				stop = true;
				next_delim = sv.size();
			}

			std::string_view dst_sv = sv.substr(delim, next_delim - delim);
			delim = next_delim + 1; // first char after the ','

			uint64_t dst;
			res = std::from_chars(dst_sv.data(), dst_sv.data() + dst_sv.size(), dst);
			if (res.ec != std::errc{})
				continue;

			// include this edge
			adj_list[src].push_back(dst);
			adj_list[dst].push_back(src);
		} while (!stop);
	}

	// assuming a complete grid, the corners have only two edges; find these
	std::vector<uint64_t> corners;

	for (auto [k, v] : adj_list) {
		if (v.size() == 2)
			corners.push_back(k);
	}

	// eccentricity of each node
	std::unordered_map<uint64_t, uint64_t> ecc;

	// BFS from every corner to compute eccentricities
	for (auto corner : corners) {
		std::unordered_set<uint64_t> visited{corner};
		std::queue<uint64_t> Q({corner});
		uint64_t dist = 0;

		while (!Q.empty()) {
			uint64_t layer_size = Q.size();
			while (layer_size-- > 0) {
				uint64_t node = Q.front();
				Q.pop();

				uint64_t cur = ecc.find(node) == ecc.end() ? dist : ecc[node];
				ecc[node] = dist > cur ? dist : cur;

				for (uint64_t neighbour : adj_list[node]) {
					if (visited.find(neighbour) != visited.end())
						continue;

					Q.push(neighbour);
					visited.insert(neighbour);
				}
			}

			dist++;
		}
	}

	// minimum eccentricity is the center
	uint64_t center;
	uint64_t center_ecc = UINT64_MAX;
	for (auto [node, eccentricity] : ecc) {
		if (eccentricity < center_ecc) {
			center = node;
			center_ecc = eccentricity;
		}
	}

	std::cout << "The center of the grid is " << center << std::endl;
	std::exit(0);
}
