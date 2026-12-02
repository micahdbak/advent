#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

#define NUM_IDS 3

// undef this for max heap (part 1)
#define MINHEAP

void bubble_down(std::vector<std::pair<int, int>>& heap, int i) {
	if (i >= heap.size()) {
		return;
	}

	int left_idx = 2*i + 1;
	int right_idx = 2*i + 2;

	auto self = heap[i];
	auto left = left_idx < heap.size() ? heap[left_idx] : std::pair<int, int>{};
	auto right = right_idx < heap.size() ? heap[right_idx] : std::pair<int, int>{};

	bool bad_node = false;

	if (left_idx < heap.size()) {
#ifdef MINHEAP
		bad_node = self.second > left.second || self.second > right.second;
#else
		bad_node = self.second < left.second || self.second < right.second;
#endif
	}

	if (!bad_node) {
		return;
	}

#ifdef MINHEAP
	if (right_idx < heap.size() && right.second < left.second) {
#else
	if (right_idx < heap.size() && right.second > left.second) {
#endif
		heap[right_idx] = self;
		heap[i] = right;
		bubble_down(heap, right_idx);
	} else {
		heap[left_idx] = self;
		heap[i] = left;
		bubble_down(heap, left_idx);
	}
}

int main(void) {
	std::filesystem::path input_path = "input.txt";
	std::ifstream input(input_path);

	if (!input) {
		std::cout << "Run this next to an input.txt." << std::endl;
		return 1;
	}

	std::unordered_map<int, int> counts{};
	for (std::string line; std::getline(input, line);) {
		int id = std::stoi(line);
		counts[id] += 1;
	}

	std::vector<std::pair<int, int>> heap{};
	for (const auto& [key, value] : counts) {
		heap.push_back(std::pair<int, int>(key, value));
	}

	counts.clear();

	// heapify
	for (std::size_t i = heap.size() / 2 + 1; i-- > 0;) {
		bubble_down(heap, i);
	}

	int result = 1;

	for (std::size_t i = 0; i < NUM_IDS && !heap.empty(); i++) {
		std::cout << heap[0].first << std::endl;
		result *= heap[0].first;

		heap[0] = heap[heap.size() - 1];
		heap.pop_back();
		bubble_down(heap, 0);
	}

	std::cout << "Multiplied: " << result << std::endl;
	return 0;
}
