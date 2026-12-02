#pragma once
class Servo {
public:
  int attach(int, int = 544, int = 2400, int = -1) { attached_ = true; return 0; }
  void detach() { attached_ = false; }
  void write(int v) { value_ = v; }
  void writeMicroseconds(int us) { us_ = us; }
  int read() const { return value_; }
  bool attached() const { return attached_; }
private:
  bool attached_ = false;
  int value_ = 90;
  int us_ = 1500;
};
