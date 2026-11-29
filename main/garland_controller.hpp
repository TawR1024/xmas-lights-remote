#pragma once
class GarlandController final {
public:
  void turn_on();
  void turn_off();

  bool isOn() const;

private:
  bool state_ = false;
};