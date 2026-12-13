#include <algorithm>
#include <charconv>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <queue>
#include <string>
#include <string_view>
#include <unordered_set>
#include <utility>
#include <vector>

#define PART2

std::string to_base(uint64_t a, uint64_t base) {
	if (a == 0) {
		return "0";
	}

	std::string str = "";

	while (a > 0) {
		str += static_cast<char>((a % base) + '0');
		a /= base;
	}

	std::reverse(str.begin(), str.end());
	return str;
}

enum Button {
	UNKNOWN = 0,
	PRESS,
	MULTIPLY,
	DIVIDE,
	FROM_TO,
	OCT,
	BKSP
};

struct ButtonPress {
	Button button;
	uint64_t num; // not for OCT, BKSP
	uint64_t to; // only for FROM_TO
};

class FancyMicrowave {
public:
	FancyMicrowave() = default;
	~FancyMicrowave() = default;

	FancyMicrowave(const FancyMicrowave&) = delete;
	FancyMicrowave& operator=(const FancyMicrowave&) = delete;

	FancyMicrowave(FancyMicrowave&&) = delete;
	FancyMicrowave& operator=(FancyMicrowave&&) = delete;

	void press(uint64_t num) {
		uint64_t new_value = this->value;

		std::string num_str = to_base(num, 10);

		for (auto c : num_str) {
			new_value *= 10;
			new_value += (c - '0') % 10;
		}

		if (new_value < 10000)
			this->value = new_value;
	}

	void multiply_by(uint64_t num) {
		uint64_t new_value = this->value * num;

		if (new_value < 10000)
			this->value = new_value;
	}

	void divide_by(uint64_t num) {
		if (num == 0)
			return;

		this->value /= num;
	}

	void from_to(uint64_t from, uint64_t to) {
		std::string str = to_base(this->value, 10);
		std::size_t pos = 0;

		std::string from_str = to_base(from, 10);
		std::string to_str = to_base(to, 10);

		while ((pos = str.find(from_str, pos)) != std::string::npos) {
			str.replace(pos, from_str.size(), to_str);
			pos += to_str.length();
		}

		uint64_t new_value = 10000;
		std::from_chars(str.data(), str.data() + str.size(), new_value);

		if (new_value < 10000)
			this->value = new_value;
	}

	void oct() {
		std::string octal = to_base(this->value, 8);
		uint64_t new_value = 10000;
		std::from_chars(octal.data(), octal.data() + octal.size(), new_value);

		if (new_value < 10000)
			this->value = new_value;
	}

	void bksp() {
		this->value /= 10;
	}

	void handle(ButtonPress& bp) {
		switch (bp.button) {
		case PRESS:    this->press(bp.num);          break;
		case MULTIPLY: this->multiply_by(bp.num);    break;
		case DIVIDE:   this->divide_by(bp.num);      break;
		case FROM_TO:  this->from_to(bp.num, bp.to); break;
		case OCT:      this->oct();                  break;
		case BKSP:     this->bksp();                 break;
		default:
			   break;
		}
	}

	uint64_t value = 0;
};

std::vector<ButtonPress> parse_buttons(std::string& line) {
	std::vector<ButtonPress> buttons;

	std::size_t start = 0;
	while ((start = line.find("[", start)) != std::string::npos) {
		std::size_t end = line.find("]", start);

		if (end == std::string::npos) {
			// malformed input
			break;
		}

		std::string_view sv = std::string_view(line).substr(start + 1, end - start - 1);
		start = end + 1; // for next loop

		ButtonPress bp{};

		switch (sv[0]) {
		case '*':
			bp.button = MULTIPLY;
			std::from_chars(sv.data() + 1, sv.data() + sv.size(), bp.num);
			break;
		case '/':
			bp.button = DIVIDE;
			std::from_chars(sv.data() + 1, sv.data() + sv.size(), bp.num);
			break;
		case 'o':
			bp.button = OCT;
			break;
		case 'b':
			bp.button = BKSP;
			break;
		}

		if (bp.button != UNKNOWN) {
			buttons.push_back(bp);
			continue;
		}

		std::size_t arrow_pos;
		if ((arrow_pos = sv.find("->")) != std::string_view::npos) {
			std::string_view lhs = sv.substr(0, arrow_pos);
			std::string_view rhs = sv.substr(arrow_pos + 2);

			bp.button = FROM_TO;
			std::from_chars(lhs.data(), lhs.data() + lhs.size(), bp.num);
			std::from_chars(rhs.data(), rhs.data() + rhs.size(), bp.to);

			buttons.push_back(bp);
			continue;
		}

		// otherwise, is press
		bp.button = PRESS;
		std::from_chars(sv.data(), sv.data() + sv.size(), bp.num);
		buttons.push_back(bp);
	}

	return buttons;
}

uint64_t sum_by_bfs(std::vector<ButtonPress> buttons, std::size_t max_depth = SIZE_MAX) {
	// whether the pair value, button has been explored already
	std::queue<std::pair<uint64_t, std::size_t>> presses;
	std::unordered_set<uint64_t> unique_values{0};
	FancyMicrowave mw;

	for (std::size_t i = 0; i < buttons.size(); i++)
		presses.push(std::pair<uint64_t, std::size_t>(0, i));

	std::size_t depth = 0;

	while (!presses.empty()) {
		std::size_t level_size = presses.size();

		for (std::size_t i = 0; i < level_size; i++) {
			auto press = presses.front();
			presses.pop();

			mw.value = press.first;
			mw.handle(buttons[press.second]);

			if (unique_values.find(mw.value) != unique_values.end())
				continue;

			unique_values.insert(mw.value);

			for (std::size_t j = 0; j < buttons.size(); j++)
				presses.push(std::pair<uint64_t, std::size_t>(mw.value, j));
		}

		depth++;

		if (depth >= max_depth)
			break;
	}

	uint64_t sum = 0;

	for (auto value : unique_values)
		sum += value;

	return sum;
}

int main() {
	std::filesystem::path input_path = "input.txt";
	std::ifstream input(input_path);

	if (!input) {
		std::cout << "Need input.txt" << std::endl;
		std::exit(1);
	}

	std::string line;
	std::getline(input, line);

	std::vector<ButtonPress> buttons = parse_buttons(line);
#ifdef PART2
	uint64_t sum = sum_by_bfs(buttons);
#else
	uint64_t sum = sum_by_bfs(buttons, 3);
#endif
	std::cout << sum << std::endl;
}
