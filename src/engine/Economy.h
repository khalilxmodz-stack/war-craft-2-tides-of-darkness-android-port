#pragma once
namespace wc2 {
struct Resources { int gold{500}; int wood{300}; };
class Economy {
public:
 const Resources& stock() const noexcept{return stock_;}
 bool spend(int gold,int wood);
 void add(int gold,int wood);
private: Resources stock_;
};
}