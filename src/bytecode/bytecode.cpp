#include "supy/bytecode/bytecode.hpp"
#include "supy/core/error.hpp"
#include <bit>
#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>
namespace supy {
namespace {
void write_u16(std::vector<std::uint8_t>& o,std::uint16_t v){o.push_back(static_cast<std::uint8_t>(v));o.push_back(static_cast<std::uint8_t>(v>>8));}
void write_u32(std::vector<std::uint8_t>& o,std::uint32_t v){for(int i=0;i<4;++i)o.push_back(static_cast<std::uint8_t>(v>>(i*8)));}
void write_u64(std::vector<std::uint8_t>& o,std::uint64_t v){for(int i=0;i<8;++i)o.push_back(static_cast<std::uint8_t>(v>>(i*8)));}
void write_string(std::vector<std::uint8_t>& o,const std::string& s){if(s.size()>kMaxStringBytes)throw Error("operand too large");write_u32(o,static_cast<std::uint32_t>(s.size()));o.insert(o.end(),s.begin(),s.end());}
class Reader {
public:
 explicit Reader(const std::vector<std::uint8_t>& b):b_(b){}
 std::uint8_t byte(){if(p_>=b_.size())throw Error("truncated bytecode");return b_[p_++];}
 std::uint16_t word(){auto a=byte();auto c=byte();return static_cast<std::uint16_t>(a|(static_cast<unsigned>(c)<<8));}
 std::uint32_t dword(){std::uint32_t v=0;for(int i=0;i<4;++i)v|=static_cast<std::uint32_t>(byte())<<(i*8);return v;}
 std::uint64_t qword(){std::uint64_t v=0;for(int i=0;i<8;++i)v|=static_cast<std::uint64_t>(byte())<<(i*8);return v;}
 std::string text(){auto n=dword();if(n>kMaxStringBytes||n>b_.size()-p_)throw Error("invalid bytecode string length");std::string s(reinterpret_cast<const char*>(b_.data()+p_),n);p_+=n;return s;}
 bool done()const noexcept{return p_==b_.size();}
private:const std::vector<std::uint8_t>& b_;std::size_t p_{0};
};
bool is_jump(Op op){return op==Op::Jump||op==Op::JumpIfFalse;}
}
std::vector<std::uint8_t> encode(const std::vector<Instruction>& code){
 if(code.empty()||code.size()>kMaxInstructions)throw Error("invalid instruction count");
 if(code.back().op!=Op::Halt)throw Error("bytecode must end with HALT");
 for(std::size_t i=0;i+1<code.size();++i)if(code[i].op==Op::Halt)throw Error("HALT is only valid as the final instruction");
 std::vector<std::uint8_t> b{'S','U','P','Y'};write_u16(b,kVersion);write_u16(b,0);write_u32(b,static_cast<std::uint32_t>(code.size()));
 for(const auto& x:code){
  b.push_back(static_cast<std::uint8_t>(x.op));
  switch(x.op){
   case Op::PushString:case Op::Load:case Op::Store:write_string(b,x.text);break;
   case Op::Function:case Op::Call:
    if(x.number<0||static_cast<std::uint64_t>(x.number)>UINT32_MAX)throw Error("invalid function arity");
    write_string(b,x.text);write_u32(b,static_cast<std::uint32_t>(x.number));break;
   case Op::PushInt:write_u64(b,static_cast<std::uint64_t>(x.number));break;
   case Op::Jump:case Op::JumpIfFalse:
    if(x.number<0||static_cast<std::uint64_t>(x.number)>=code.size())throw Error("invalid jump target");
    write_u32(b,static_cast<std::uint32_t>(x.number));break;
   case Op::PushBool:if(x.number!=0&&x.number!=1)throw Error("invalid boolean operand");b.push_back(static_cast<std::uint8_t>(x.number));break;
   case Op::Concat:case Op::Print:case Op::AddInt:case Op::AddDynamic:case Op::StringLength:case Op::Equal:case Op::LessInt:case Op::GreaterInt:case Op::Return:case Op::SubInt:case Op::MulInt:case Op::DivInt:case Op::ModInt:case Op::NegInt:case Op::Halt:break;
  }
  if(b.size()>kMaxFileBytes)throw Error("binary too large");
 }
 return b;
}
std::vector<Instruction> decode(const std::vector<std::uint8_t>& b){
 if(b.size()<12||b.size()>kMaxFileBytes)throw Error("invalid bytecode size");
 Reader r(b);if(r.byte()!='S'||r.byte()!='U'||r.byte()!='P'||r.byte()!='Y')throw Error("invalid SUPY binary signature");
 if(r.word()!=kVersion)throw Error("unsupported bytecode version");if(r.word()!=0)throw Error("unsupported bytecode flags");
 const auto count=r.dword();if(count==0||count>kMaxInstructions)throw Error("invalid instruction count");
 std::vector<Instruction> code;code.reserve(count);
 for(std::uint32_t i=0;i<count;++i){
  Instruction x{static_cast<Op>(r.byte()),{}};
  switch(x.op){
   case Op::PushString:case Op::Load:case Op::Store:x.text=r.text();break;
   case Op::Function:case Op::Call:x.text=r.text();x.number=static_cast<std::int64_t>(r.dword());break;
   case Op::PushInt:x.number=std::bit_cast<std::int64_t>(r.qword());break;
   case Op::Jump:case Op::JumpIfFalse:x.number=static_cast<std::int64_t>(r.dword());break;
   case Op::PushBool:{const auto v=r.byte();if(v>1)throw Error("invalid boolean operand");x.number=v;break;}
   case Op::Concat:case Op::Print:case Op::AddInt:case Op::AddDynamic:case Op::StringLength:case Op::Equal:case Op::LessInt:case Op::GreaterInt:case Op::Return:case Op::SubInt:case Op::MulInt:case Op::DivInt:case Op::ModInt:case Op::NegInt:case Op::Halt:break;
   default:throw Error("unknown opcode");
  }code.push_back(std::move(x));
 }
 if(!r.done())throw Error("trailing bytecode data");if(code.back().op!=Op::Halt)throw Error("missing HALT");
 for(std::size_t i=0;i+1<code.size();++i)if(code[i].op==Op::Halt)throw Error("HALT is only valid as the final instruction");
 for(const auto& x:code)if(is_jump(x.op)&&(x.number<0||static_cast<std::uint64_t>(x.number)>=code.size()))throw Error("invalid jump target");
 std::unordered_set<std::string> function_names;
 std::unordered_map<std::string,std::uint32_t> function_arities;
 for(std::size_t i=0;i<code.size();++i)if(code[i].op==Op::Function) {
  if(code[i].text.empty()||i+1>=code.size()||code[i].number<0||
    static_cast<std::uint64_t>(code[i].number)>UINT32_MAX||!function_names.insert(code[i].text).second)
   throw Error("invalid or duplicate function marker");
  const auto arity=static_cast<std::size_t>(code[i].number);
  if(arity>code.size()-i-1) throw Error("truncated function parameter binding prologue");
  for(std::size_t parameter=1;parameter<=arity;++parameter) {
   if(code[i+parameter].op!=Op::Store||code[i+parameter].text.empty())
    throw Error("invalid function parameter binding prologue");
  }
  function_arities.emplace(code[i].text,static_cast<std::uint32_t>(code[i].number));
 }
 const std::unordered_map<std::string,std::uint32_t> native_arities={
  {"strings.trim",1},{"strings.replace_all",3},{"math.gcd",2},{"numeric.parse_i64",1},
  {"encoding.valid_utf8",1},{"validation.identifier",1},{"validation.ascii_digits",1},
  {"time.unix_millis",0},{"hash.fnv1a64",1}
 };
 for(const auto& x:code)if(x.op==Op::Call) {
  const auto target=function_arities.find(x.text);
  if(target!=function_arities.end()) {
   if(x.number<0||static_cast<std::uint64_t>(x.number)!=target->second)
    throw Error("call argument count does not match function arity");
   continue;
  }
  const auto native=native_arities.find(x.text);
  if(native==native_arities.end()) throw Error("call references an undefined function");
  if(x.number<0||static_cast<std::uint64_t>(x.number)!=native->second)
   throw Error("native call argument count does not match function arity");
 }
 return code;
}
}