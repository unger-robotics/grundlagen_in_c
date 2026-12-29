// ju -- 6-Jan-19 -- class-led.cpp
#include <iostream>
#include <string>

class Led {
public:
  std::string name;
  int color = 0;

  void set_active(bool is_active) { is_active_ = is_active; }
  bool is_active() const { return is_active_; }

private:
  bool is_active_ = false;
};

int main() {
  constexpr int green = 1;
  Led led;
  led.name = "led1";
  led.color = green;
  led.set_active(true);
  std::cout << "Name: " << led.name << " - Color: " << led.color << " - State: " << led.is_active()
            << '\n';
  return 0;
}
