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

	if (corners.size() != 4) {
		std::cout << "Bad input: should be a full grid" << std::endl;
		std::exit(1);
	}

	// eccentricity of each node
	std::unordered_map<uint64_t, uint64_t> ecc;

	// distance from each node to each corner; for coordinates, later
	std::unordered_map<uint64_t, uint64_t> corner_dist[4];

	// BFS from every corner to compute eccentricities
	for (std::size_t i = 0; i < std::size(corner_dist); i++) {
		uint64_t corner = corners[i];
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

				// track the distance to corner i from this node
				corner_dist[i][node] = dist;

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

	std::cout << "PART 1: " << center << std::endl;

	// -- part 2: coordinates of a specific vertex --

	if (adj_list.find(1) == adj_list.end() ||
	    adj_list.find(2) == adj_list.end() ||
	    adj_list.find(3) == adj_list.end() ||
	    adj_list.find(2026) == adj_list.end()) {
		std::cout << "Bad input: need ids 1, 2, 3, and 2026" << std::endl;
		std::exit(1);
	}

	// for each light 1..3 compute coordinates relative to two adjacent corners
	// idea: treat the two adjacent corners as the top left and top right
	// then, can deduce from distance to tl and tr the relative x coord and y coord

	std::size_t tl = 0;
	std::size_t tr = 1;

	// select adjacent corner to 0
	for (std::size_t i = 2; i < std::size(corner_dist); i++) {
		if (corner_dist[tl][corners[i]] < corner_dist[tl][corners[tr]]) {
			tr = i;
			break;
		}

		// if corners 3 and 4 don't validate the above,
		// then corner 2 is already adjacent
	}

	int64_t w = corner_dist[tl][corners[tr]];

	std::vector<std::pair<int64_t, int64_t>> coords;

	// find our coordinates for lights 1..3
	for (uint64_t id = 1; id <= 3; id++) {
		/*
		 * d0 = x + y
		 * d1 = (w - x) + y
		 *
		 * => y = d0 - x [eq 2]
		 * => y = d1 - w + x
		 *
		 * => d0 - x = d1 - w + x
		 * => 2x = d0 - d1 + w [eq 1]
		 */

		// eq 1
		int64_t x = static_cast<int64_t>(corner_dist[tl][id]) -
		            static_cast<int64_t>(corner_dist[tr][id]) + w;
		x /= 2;

		// eq 2
		int64_t y = static_cast<int64_t>(corner_dist[tl][id]) - x;

		coords.push_back(std::pair<uint64_t, uint64_t>{x, y});
	}

	// provided coordinates for lights 1..3
	std::vector<std::pair<int64_t, int64_t>> provided{
		{47, 30}, {29, 59}, {56, 35}
	};

	// find valid transformation from (x, y) -> provided (x*, y*) for lights 1..2
	// each possible transformation is of the form: M * (x, y) + t where:
	// - M is a matrix that might rotate, mirror, etc.
	// - t is a vector that translates

	int64_t matrices[8][4] = {
		{1, 0, 0, 1},
		{1, 0, 0, -1},
		{-1, 0, 0, 1},
		{-1, 0, 0, -1},
		{0, 1, 1, 0},
		{0, 1, -1, 0},
		{0, -1, 1, 0},
		{0, -1, -1, 0}
	};

	std::size_t matrix = SIZE_MAX;
	int64_t tx;
	int64_t ty;

	// search transformations
	for (std::size_t i = 0; i < std::size(matrices); i++) {
		tx = INT64_MAX;
		ty = INT64_MAX;
		bool matches = true;

		// across lights 1..3
		for (std::size_t j = 0; j < 3; j++) {
			auto coord = coords[j];
			int64_t x = coord.first;
			int64_t y = coord.second;

			// apply matrix
			int64_t* M = matrices[i];
			int64_t mx = M[0] * x + M[1] * y;
			int64_t my = M[2] * x + M[3] * y;

			int64_t j_tx = provided[j].first - mx;
			int64_t j_ty = provided[j].second - my;

			if (tx == INT64_MAX) {
				tx = j_tx;
				ty = j_ty;
				continue;
			}

			if (tx != j_tx || ty != j_ty) {
				matches = false;
				break;
			}
		}

		if (matches) {
			matrix = i;
			break;
			// tx, ty is already stored
		}
	}

	if (matrix == SIZE_MAX) {
		std::cout << "PART 2: Couldn't find a transformation" << std::endl;
		std::exit(1);
	}

	// apply matrix, tx, and ty for id 2026
	int64_t x = static_cast<int64_t>(corner_dist[tl][2026]) -
	            static_cast<int64_t>(corner_dist[tr][2026]) + w;
	x /= 2;
	int64_t y = static_cast<int64_t>(corner_dist[tl][2026]) - x;

	int64_t* M = matrices[matrix];
	int64_t mx = M[0] * x + M[1] * y;
	int64_t my = M[2] * x + M[3] * y;

	mx += tx;
	my += ty;

	std::cout << "PART 2: " << mx << "," << my << std::endl;
	std::exit(0);
}
