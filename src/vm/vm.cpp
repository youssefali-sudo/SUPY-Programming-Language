#include "supy/vm/vm.hpp"
#include "supy/core/error.hpp"
#include <iostream>
#include <limits>
#include <string>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>
namespace supy {
namespace {
using Value=std::variant<std::string,std::int64_t,bool>;
std::string show(const Value& v){
 if(const auto* s=std::get_if<std::string>(&v))return *s;
 if(const auto* n=std::get_if<std::int64_t>(&v))return std::to_string(*n);
 return std::get<bool>(v)?"true":"false";
}
}
void execute(const std::vector<Instruction>& code){
 std::vector<Value> stack;std::unordered_map<std::string,Value> vars;
 std::unordered_map<std::string,std::size_t> functions;
 for(std::size_t i=0;i<code.size();++i)if(code[i].op==Op::Function){
  if(i+1>=code.size()||!functions.emplace(code[i].text,i+1).second)
   throw Error("invalid or duplicate function marker");
 }
 std::vector<std::size_t> returns;
 const auto pop=[&]()->Value{if(stack.empty())throw Error("VM stack underflow");auto v=std::move(stack.back());stack.pop_back();return v;};
 std::size_t ip=0;std::size_t steps=0;
 while(ip<code.size()){
  if(++steps>kMaxInstructions)throw Error("VM instruction limit exceeded");
  const auto& x=code[ip];
  switch(x.op){
   case Op::PushString:stack.emplace_back(x.text);break;
   case Op::PushInt:stack.emplace_back(x.number);break;
   case Op::PushBool:stack.emplace_back(x.number==1);break;
   case Op::Load:{const auto it=vars.find(x.text);if(it==vars.end())throw Error("undefined variable: "+x.text);stack.push_back(it->second);break;}
   case Op::Store:vars[x.text]=pop();break;
   case Op::Concat:{const auto rv=pop(),lv=pop();const auto right=show(rv),left=show(lv);if(right.size()>kMaxStringBytes||left.size()>kMaxStringBytes-right.size())throw Error("concatenated string too large");stack.emplace_back(left+right);break;}
   case Op::StringLength:{const auto v=pop();const auto* s=std::get_if<std::string>(&v);if(!s)throw Error("STRING_LENGTH expects a string operand");if(s->size()>static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max()))throw Error("string length exceeds integer range");stack.emplace_back(static_cast<std::int64_t>(s->size()));break;}
   case Op::AddInt:{
    const auto rv=pop(),lv=pop();
    const auto* right=std::get_if<std::int64_t>(&rv);
    const auto* left=std::get_if<std::int64_t>(&lv);
    if(!left||!right)throw Error("ADD_INT expects integer operands");
    if((*right>0&&*left>std::numeric_limits<std::int64_t>::max()-*right)||(*right<0&&*left<std::numeric_limits<std::int64_t>::min()-*right))throw Error("integer addition overflow");
    stack.emplace_back(*left+*right);break;
   }
   case Op::SubInt:case Op::MulInt:case Op::DivInt:case Op::ModInt:{
    const auto rv=pop(),lv=pop();
    const auto* right=std::get_if<std::int64_t>(&rv);
    const auto* left=std::get_if<std::int64_t>(&lv);
    if(!left||!right)throw Error("integer arithmetic expects integer operands");
    const auto min=std::numeric_limits<std::int64_t>::min();
    const auto max=std::numeric_limits<std::int64_t>::max();
    if(x.op==Op::SubInt){
     if((*right<0&&*left>max+*right)||(*right>0&&*left<min+*right))throw Error("integer subtraction overflow");
     stack.emplace_back(*left-*right);
    } else if(x.op==Op::MulInt){
     if(*left>0){if((*right>0&&*left>max/ *right)||(*right<0&&*right<min/ *left))throw Error("integer multiplication overflow");}
     else if(*left<0){if((*right>0&&*left<min/ *right)||(*right<0&&*right<max/ *left))throw Error("integer multiplication overflow");}
     stack.emplace_back(*left * *right);
    } else if(x.op==Op::DivInt){
     if(*right==0)throw Error("integer division by zero");
     if(*left==min&&*right==-1)throw Error("integer division overflow");
     stack.emplace_back(*left / *right);
    } else {
     if(*right==0)throw Error("integer modulo by zero");
     if(*left==min&&*right==-1)stack.emplace_back(std::int64_t{0});
     else stack.emplace_back(*left % *right);
    }
    break;
   }
   case Op::AddDynamic:{
    const auto rv=pop(),lv=pop();
    if(const auto* integer_left=std::get_if<std::int64_t>(&lv)){
     const auto* integer_right=std::get_if<std::int64_t>(&rv);
     if(!integer_right)throw Error("dynamic addition requires matching operand types");
     if((*integer_right>0&&*integer_left>std::numeric_limits<std::int64_t>::max()-*integer_right)||(*integer_right<0&&*integer_left<std::numeric_limits<std::int64_t>::min()-*integer_right))throw Error("integer addition overflow");
     stack.emplace_back(*integer_left+*integer_right);
    } else if(const auto* string_left=std::get_if<std::string>(&lv)){
     const auto* string_right=std::get_if<std::string>(&rv);
     if(!string_right)throw Error("dynamic addition requires matching operand types");
     if(string_right->size()>kMaxStringBytes||string_left->size()>kMaxStringBytes-string_right->size())throw Error("concatenated string too large");
     stack.emplace_back(*string_left+*string_right);
    } else throw Error("dynamic addition does not accept booleans");
    break;
   }
   case Op::Not:{const auto v=pop();const auto* b=std::get_if<bool>(&v);if(!b)throw Error("NOT expects a boolean operand");stack.emplace_back(!*b);break;}
   case Op::NegateInt:{const auto v=pop();const auto* n=std::get_if<std::int64_t>(&v);if(!n)throw Error("NEGATE_INT expects an integer operand");if(*n==std::numeric_limits<std::int64_t>::min())throw Error("integer negation overflow");stack.emplace_back(-*n);break;}
   case Op::Equal:{const auto r=pop(),l=pop();if(l.index()!=r.index())throw Error("EQUAL expects operands of the same type");stack.emplace_back(l==r);break;}
   case Op::NotEqual:{const auto r=pop(),l=pop();if(l.index()!=r.index())throw Error("NOT_EQUAL expects operands of the same type");stack.emplace_back(l!=r);break;}
   case Op::LessInt:case Op::LessEqualInt:case Op::GreaterInt:case Op::GreaterEqualInt:{const auto rv=pop(),lv=pop();const auto* r=std::get_if<std::int64_t>(&rv);const auto* l=std::get_if<std::int64_t>(&lv);if(!l||!r)throw Error("integer comparison expects integer operands");stack.emplace_back(x.op==Op::LessInt?*l<*r:(x.op==Op::LessEqualInt?*l<=*r:(x.op==Op::GreaterInt?*l>*r:*l>=*r)));break;}
   case Op::JumpIfFalse:{const auto v=pop();const auto* b=std::get_if<bool>(&v);if(!b)throw Error("JUMP_IF_FALSE expects boolean");if(!*b){ip=static_cast<std::size_t>(x.number);continue;}break;}
   case Op::Jump:ip=static_cast<std::size_t>(x.number);continue;
   case Op::Call:{const auto target=functions.find(x.text);if(target==functions.end())throw Error("undefined function: "+x.text);if(returns.size()>=kMaxInstructions)throw Error("function call depth exceeded");returns.push_back(ip+1);ip=target->second;continue;}
   case Op::Return:if(returns.empty())throw Error("RETURN outside function call");ip=returns.back();returns.pop_back();continue;
   case Op::Function:throw Error("function body entered without CALL");
   case Op::Print:std::cout<<show(pop())<<'\n';break;
   case Op::Halt:if(!returns.empty())throw Error("HALT reached inside function");return;
  }
  ++ip;
 }
 throw Error("program ended without HALT");
}
}