#include "supy/vm/vm.hpp"
#include "supy/core/error.hpp"
#include "supy/stdlib/strings.hpp"
#include "supy/stdlib/math.hpp"
#include "supy/stdlib/numeric.hpp"
#include "supy/stdlib/encoding.hpp"
#include "supy/stdlib/validation.hpp"
#include "supy/stdlib/time.hpp"
#include "supy/stdlib/hash.hpp"
#include <iostream>
#include <bit>
#include <limits>
#include <string>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>
namespace supy {
namespace {
using Value=std::variant<std::string,std::int64_t,bool>;
struct FunctionInfo { std::size_t entry; std::uint32_t arity; };
struct Frame {
    std::unordered_map<std::string,Value> variables;
    std::size_t return_ip{0};
    std::size_t stack_base{0};
};
std::string show(const Value& v){
 if(const auto* s=std::get_if<std::string>(&v))return *s;
 if(const auto* n=std::get_if<std::int64_t>(&v))return std::to_string(*n);
 return std::get<bool>(v)?"true":"false";
}
}
void execute(const std::vector<Instruction>& code){
 std::vector<Value> stack;
 std::unordered_map<std::string,FunctionInfo> functions;
 for(std::size_t i=0;i<code.size();++i)if(code[i].op==Op::Function){
  if(i+1>=code.size()||code[i].number<0||
     !functions.emplace(code[i].text,FunctionInfo{i+1,static_cast<std::uint32_t>(code[i].number)}).second)
   throw Error("invalid or duplicate function marker");
 }
 std::vector<Frame> frames(1);
 const auto pop=[&]()->Value{if(stack.empty())throw Error("VM stack underflow");auto v=std::move(stack.back());stack.pop_back();return v;};
 std::size_t ip=0,steps=0;
 while(ip<code.size()){
  if(++steps>kMaxInstructions)throw Error("VM instruction limit exceeded");
  const auto& x=code[ip];
  auto& vars=frames.back().variables;
  switch(x.op){
   case Op::PushString:stack.emplace_back(x.text);break;
   case Op::PushInt:stack.emplace_back(x.number);break;
   case Op::PushBool:stack.emplace_back(x.number==1);break;
   case Op::Load:{const auto it=vars.find(x.text);if(it==vars.end())throw Error("undefined variable: "+x.text);stack.push_back(it->second);break;}
   case Op::Store:vars[x.text]=pop();break;
   case Op::Concat:{const auto rv=pop(),lv=pop();const auto right=show(rv),left=show(lv);if(right.size()>kMaxStringBytes||left.size()>kMaxStringBytes-right.size())throw Error("concatenated string too large");stack.emplace_back(left+right);break;}
   case Op::StringLength:{const auto v=pop();const auto* s=std::get_if<std::string>(&v);if(!s)throw Error("STRING_LENGTH expects a string operand");if(s->size()>static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max()))throw Error("string length exceeds integer range");stack.emplace_back(static_cast<std::int64_t>(s->size()));break;}
   case Op::AddInt:{
    const auto rv=pop(),lv=pop();const auto* right=std::get_if<std::int64_t>(&rv);const auto* left=std::get_if<std::int64_t>(&lv);
    if(!left||!right)throw Error("ADD_INT expects integer operands");
    if((*right>0&&*left>std::numeric_limits<std::int64_t>::max()-*right)||(*right<0&&*left<std::numeric_limits<std::int64_t>::min()-*right))throw Error("integer addition overflow");
    stack.emplace_back(*left+*right);break;
   }
   case Op::SubInt:case Op::MulInt:case Op::DivInt:case Op::ModInt:{
    const auto rv=pop(),lv=pop(); const auto* right=std::get_if<std::int64_t>(&rv); const auto* left=std::get_if<std::int64_t>(&lv);
    if(!left||!right)throw Error("arithmetic operator expects integer operands");
    std::int64_t result=0;
    if(x.op==Op::SubInt){
     if((*right<0&&*left>std::numeric_limits<std::int64_t>::max()+*right)||(*right>0&&*left<std::numeric_limits<std::int64_t>::min()+*right))throw Error("integer subtraction overflow");
     result=*left-*right;
    } else if(x.op==Op::MulInt){
     if(*left!=0&&*right!=0){
      if((*left==-1&&*right==std::numeric_limits<std::int64_t>::min())||(*right==-1&&*left==std::numeric_limits<std::int64_t>::min()))throw Error("integer multiplication overflow");
      if(*left>0 ? (*right>0 ? *left>std::numeric_limits<std::int64_t>::max()/ *right : *right<std::numeric_limits<std::int64_t>::min()/ *left)
                 : (*right>0 ? *left<std::numeric_limits<std::int64_t>::min()/ *right : *left<std::numeric_limits<std::int64_t>::max()/ *right))throw Error("integer multiplication overflow");
     }
     result=*left**right;
    } else {
     if(*right==0)throw Error("division by zero");
     if(*left==std::numeric_limits<std::int64_t>::min()&&*right==-1)throw Error("integer division overflow");
     result=x.op==Op::DivInt?*left/ *right:*left% *right;
    }
    stack.emplace_back(result);break;
   }
   case Op::NegInt:{const auto value=pop();const auto* integer=std::get_if<std::int64_t>(&value);if(!integer)throw Error("unary '-' expects an integer");if(*integer==std::numeric_limits<std::int64_t>::min())throw Error("integer negation overflow");stack.emplace_back(-*integer);break;}
   case Op::AddDynamic:{
    const auto rv=pop(),lv=pop();
    if(const auto* l=std::get_if<std::int64_t>(&lv)){const auto* r=std::get_if<std::int64_t>(&rv);if(!r)throw Error("dynamic addition requires matching operand types");if((*r>0&&*l>std::numeric_limits<std::int64_t>::max()-*r)||(*r<0&&*l<std::numeric_limits<std::int64_t>::min()-*r))throw Error("integer addition overflow");stack.emplace_back(*l+*r);}
    else if(const auto* string_left=std::get_if<std::string>(&lv)){const auto* string_right=std::get_if<std::string>(&rv);if(!string_right)throw Error("dynamic addition requires matching operand types");if(string_right->size()>kMaxStringBytes||string_left->size()>kMaxStringBytes-string_right->size())throw Error("concatenated string too large");stack.emplace_back(*string_left+*string_right);}
    else throw Error("dynamic addition does not accept booleans");
    break;
   }
   case Op::Equal:{const auto r=pop(),l=pop();if(l.index()!=r.index())throw Error("EQUAL expects operands of the same type");stack.emplace_back(l==r);break;}
   case Op::LessInt:case Op::GreaterInt:{const auto rv=pop(),lv=pop();const auto* r=std::get_if<std::int64_t>(&rv);const auto* l=std::get_if<std::int64_t>(&lv);if(!l||!r)throw Error("integer comparison expects integer operands");stack.emplace_back(x.op==Op::LessInt?*l<*r:*l>*r);break;}
   case Op::JumpIfFalse:{const auto v=pop();const auto* b=std::get_if<bool>(&v);if(!b)throw Error("JUMP_IF_FALSE expects boolean");if(!*b){ip=static_cast<std::size_t>(x.number);continue;}break;}
   case Op::Jump:ip=static_cast<std::size_t>(x.number);continue;
   case Op::Call:{
    const auto argc=static_cast<std::size_t>(x.number);
    if(stack.size()<argc)throw Error("not enough arguments on VM stack");
    const auto target=functions.find(x.text);
    if(target!=functions.end()) {
     if(argc!=target->second.arity)throw Error("function argument count mismatch");
     if(frames.size()>=256)throw Error("maximum function call depth exceeded");
     frames.push_back(Frame{{},ip+1,stack.size()-argc});ip=target->second.entry;continue;
    }
    std::vector<Value> args(argc);
    for(std::size_t i=argc;i>0;--i)args[i-1]=pop();
    const auto string_arg=[&](std::size_t index)->const std::string& {
     if(index>=args.size())throw Error("native argument index out of range");
     const auto* value=std::get_if<std::string>(&args[index]);
     if(!value)throw Error("native function expected a string argument");
     return *value;
    };
    const auto integer_arg=[&](std::size_t index)->std::int64_t {
     if(index>=args.size())throw Error("native argument index out of range");
     const auto* value=std::get_if<std::int64_t>(&args[index]);
     if(!value)throw Error("native function expected an integer argument");
     return *value;
    };
    if(x.text=="strings.trim") stack.emplace_back(stdlib::strings::trim(string_arg(0)));
    else if(x.text=="strings.replace_all") stack.emplace_back(stdlib::strings::replace_all(string_arg(0),string_arg(1),string_arg(2)));
    else if(x.text=="math.gcd") {
     const auto left=integer_arg(0),right=integer_arg(1);
     if(left<0||right<0)throw Error("math.gcd expects non-negative integers");
     stack.emplace_back(static_cast<std::int64_t>(stdlib::math::gcd(static_cast<std::uint64_t>(left),static_cast<std::uint64_t>(right))));
    }
    else if(x.text=="numeric.parse_i64") {
     const auto parsed=stdlib::numeric::parse_i64(string_arg(0));
     if(!parsed)throw Error("numeric.parse_i64: invalid signed 64-bit integer");
     stack.emplace_back(*parsed);
    }
    else if(x.text=="encoding.valid_utf8") stack.emplace_back(stdlib::encoding::valid_utf8(string_arg(0)));
    else if(x.text=="validation.identifier") stack.emplace_back(stdlib::validation::identifier(string_arg(0)));
    else if(x.text=="validation.ascii_digits") stack.emplace_back(stdlib::validation::ascii_digits(string_arg(0)));
    else if(x.text=="time.unix_millis") stack.emplace_back(stdlib::time::unix_millis());
    else if(x.text=="hash.fnv1a64") stack.emplace_back(std::bit_cast<std::int64_t>(stdlib::hash::fnv1a64(string_arg(0))));
    else throw Error("undefined function: "+x.text);
    break;
   }
   case Op::Return:{
    if(frames.size()==1)throw Error("RETURN outside function call");
    if(stack.size()<=frames.back().stack_base)throw Error("function returned without a value");
    Value result=pop();const auto return_ip=frames.back().return_ip;const auto base=frames.back().stack_base;
    stack.resize(base);frames.pop_back();stack.push_back(std::move(result));ip=return_ip;continue;
   }
   case Op::Function:throw Error("function body entered without CALL");
   case Op::Print:std::cout<<show(pop())<<'\n';break;
   case Op::Halt:if(frames.size()!=1)throw Error("HALT reached inside function");return;
  }
  ++ip;
 }
 throw Error("program ended without HALT");
}
}