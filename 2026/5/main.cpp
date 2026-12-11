#include <algorithm>
#include <charconv>
#include <cstdlib>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <string>

std::string to_base(unsigned int a, std::size_t base) {
	if (a == 0) {
		return "0";
	}

	std::string str = "";

	while (a > 0) {
		str += (a % base) + '0';
		a /= base;
	}

	std::reverse(str.begin(), str.end());
	return str;
}

class FancyMicrowave {
public:
	FancyMicrowave() = default;
	~FancyMicrowave() = default;

	FancyMicrowave(const FancyMicrowave&) = delete;
	FancyMicrowave& operator=(const FancyMicrowave&) = delete;

	FancyMicrowave(FancyMicrowave&&) = delete;
	FancyMicrowave& operator=(FancyMicrowave&&) = delete;

	void press(std::string_view num) {
		if (this->value_str == "0")
			this->value_str = num;
		else
			this->value_str += num;
	}

	void multiply_by(std::string_view num) {
		unsigned int value, multiplicand;

		std::string& v = this->value_str;
		std::from_chars(v.data(), v.data() + v.size(), value, 10);
		std::from_chars(num.data(), num.data() + num.size(), multiplicand, 10);

		value *= multiplicand;
		this->value_str = to_base(value, 10);
	}

	void divide_by(std::string_view num) {
		unsigned int value, divisor;

		std::string& v = this->value_str;
		std::from_chars(v.data(), v.data() + v.size(), value, 10);
		std::from_chars(num.data(), num.data() + num.size(), divisor, 10);

		value /= divisor;
		this->value_str = to_base(value, 10);
	}

	void from_to(std::string_view from, std::string_view to) {
		std::size_t pos = 0;

		while ((pos = this->value_str.find(from, pos)) != std::string::npos) {
			this->value_str.replace(pos, from.size(), to);
			pos += to.length();
		}
	}

	void oct() {
		unsigned int value;
		std::string& v = this->value_str;
		std::from_chars(v.data(), v.data() + v.size(), value, 10);
		this->value_str = to_base(value, 8);
	}

	void bksp() {
		this->value_str.pop_back();

		if (this->value_str.empty())
			this->value_str = "0";
	}

	void reset() {
		this->value_str = "0";
	}

	std::string value_str = "0";
};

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
	std::string_view num; // not for OCT, BKSP
	std::string_view to; // only for FROM_TO
};

int main() {
	std::filesystem::path input_path = "input.txt";
	std::ifstream input(input_path);

	if (!input) {
		std::cout << "Need input.txt" << std::endl;
		std::exit(1);
	}

	std::string line;
	std::getline(input, line);
	std::vector<ButtonPress> buttons;

	// parse available buttons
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
			bp.num = sv.substr(1);
			break;
		case '/':
			bp.button = DIVIDE;
			bp.num = sv.substr(1);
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
			bp.num = lhs;
			bp.to = rhs;

			buttons.push_back(bp);
			continue;
		}

		// otherwise, is press
		bp.button = PRESS;
		bp.num = sv;
		buttons.push_back(bp);
	}

	std::set<unsigned int> unique_nums;
	unique_nums.insert(0);
	FancyMicrowave mw;

	for (std::size_t num_pressed = 1; num_pressed < 4; num_pressed++) {
		std::vector<std::size_t> pressed(num_pressed, 0);

		// exhaust all combinations of num_pressed buttons
		for (;;) {
			mw.reset();

			for (std::size_t i = 0; i < num_pressed; i++) {
				ButtonPress& bp = buttons[pressed[i]];

				switch (bp.button) {
				case PRESS:    mw.press(bp.num);          break;
				case MULTIPLY: mw.multiply_by(bp.num);    break;
				case DIVIDE:   mw.divide_by(bp.num);      break;
				case FROM_TO:  mw.from_to(bp.num, bp.to); break;
				case OCT:      mw.oct();                  break;
				case BKSP:     mw.bksp();                 break;
				default:
					   break;
				}
			}

			unsigned int value;
			std::from_chars(mw.value_str.data(), mw.value_str.data() + mw.value_str.size(), value);

			if (unique_nums.find(value) == unique_nums.end())
				unique_nums.insert(value);

			// increment for next combination

			std::size_t pos = num_pressed - 1;
			bool exhausted = false;

			// "roll over" each index
			while (++pressed[pos] == buttons.size()) {
				pressed[pos] = 0;

				if (pos == 0) {
					exhausted = true;
					break;
				}

				--pos;
			}

			if (exhausted)
				break;
		}
	}

	unsigned int sum = 0;

	for (auto num : unique_nums)
		sum += num;

	std::cout << sum << std::endl;
}
