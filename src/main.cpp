#include <cstdint>
#include <bit>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <variant>
#include <utility>
#include <vector>
#include <unordered_map>
#include "supy/lexer/lexer.hpp"
#include "supy/semantic/analyzer.hpp"
#include "supy/syntax/parser.hpp"

namespace fs = std::filesystem;
namespace supy {
class Error : public std::runtime_error { public: using std::runtime_error::runtime_error; };
constexpr std::uint16_t kVersion=1;
constexpr std::uint32_t kMaxFileBytes=64U*1024U*1024U, kMaxStringBytes=16U*1024U*1024U, kMaxInstructions=1U*1024U*1024U;
constexpr std::size_t kMaxSourceBytes=8U*1024U*1024U;
enum class Op:std::uint8_t{PushString=1,PushInt=2,Load=3,Store=4,Concat=5,Print=6,AddInt=7,Halt=255};
struct Instruction{Op op;std::string text;std::int64_t number=0;};

void compile_expression(const Expression& expression, std::vector<Instruction>& code) {
 switch (expression.kind) {
  case Expression::Kind::String: code.push_back({Op::PushString, expression.string_value}); return;
  case Expression::Kind::Integer: code.push_back({Op::PushInt, {}, expression.integer_value}); return;
  case Expression::Kind::Name: code.push_back({Op::Load, expression.string_value}); return;
  case Expression::Kind::Add:
   if (!expression.left || !expression.right) throw Error("incomplete addition expression");
   compile_expression(*expression.left, code);
   compile_expression(*expression.right, code);
   code.push_back({expression.inferred_type == ValueType::Integer ? Op::AddInt : Op::Concat, {}});
   return;
 }
 throw Error("unsupported expression kind");
}
std::vector<Instruction> compile_program(const Program& program) {
 std::vector<Instruction> code;
 for (const auto& statement : program.statements) {
  if (!statement.expression) throw Error("statement has no expression");
  compile_expression(*statement.expression, code);
  code.push_back({statement.kind == Statement::Kind::Let ? Op::Store : Op::Print,
                  statement.kind == Statement::Kind::Let ? statement.name : std::string{}});
  if (code.size() >= kMaxInstructions) throw Error("too many instructions");
 }
 code.push_back({Op::Halt, {}});
 return code;
}

void u16(std::vector<std::uint8_t>&b,std::uint16_t v){b.push_back(static_cast<std::uint8_t>(v));b.push_back(static_cast<std::uint8_t>(v>>8));}
void u32(std::vector<std::uint8_t>&b,std::uint32_t v){for(int i=0;i<4;i++)b.push_back(static_cast<std::uint8_t>(v>>(i*8)));}
void u64(std::vector<std::uint8_t>&b,std::uint64_t v){for(int i=0;i<8;i++)b.push_back(static_cast<std::uint8_t>(v>>(i*8)));}
void str(std::vector<std::uint8_t>&b,const std::string&s){if(s.size()>kMaxStringBytes)throw Error("operand too large");u32(b,static_cast<std::uint32_t>(s.size()));b.insert(b.end(),s.begin(),s.end());}
std::vector<std::uint8_t> encode(const std::vector<Instruction>&c){
 std::vector<std::uint8_t>b{'S','U','P','Y'};u16(b,kVersion);u16(b,0);u32(b,static_cast<std::uint32_t>(c.size()));
 for(const auto&i:c){b.push_back(static_cast<std::uint8_t>(i.op));switch(i.op){case Op::PushString:case Op::Load:case Op::Store:str(b,i.text);break;case Op::PushInt:u64(b,static_cast<std::uint64_t>(i.number));break;default:break;}if(b.size()>kMaxFileBytes)throw Error("binary too large");}return b;
}
class Reader{
 const std::vector<std::uint8_t>&b_;std::size_t p_=0;
public:
 explicit Reader(const std::vector<std::uint8_t>&b):b_(b){}
 std::uint8_t byte(){if(p_>=b_.size())throw Error("truncated bytecode");return b_[p_++];}
 std::uint16_t word(){auto a=byte();auto z=byte();return static_cast<std::uint16_t>(a|(static_cast<unsigned>(z)<<8));}
 std::uint32_t dword(){std::uint32_t v=0;for(int i=0;i<4;i++)v|=static_cast<std::uint32_t>(byte())<<(i*8);return v;}
 std::uint64_t qword(){std::uint64_t v=0;for(int i=0;i<8;i++)v|=static_cast<std::uint64_t>(byte())<<(i*8);return v;}
 std::string text(){auto n=dword();if(n>kMaxStringBytes||n>b_.size()-p_)throw Error("invalid bytecode string length");std::string s(reinterpret_cast<const char*>(b_.data()+p_),n);p_+=n;return s;}
 bool done()const{return p_==b_.size();}
};
std::vector<Instruction> decode(const std::vector<std::uint8_t>&b){
 if(b.size()<12||b.size()>kMaxFileBytes)throw Error("invalid bytecode size");Reader r(b);
 if(r.byte()!='S'||r.byte()!='U'||r.byte()!='P'||r.byte()!='Y')throw Error("invalid SUPY binary signature");
 if(r.word()!=kVersion)throw Error("unsupported bytecode version");if(r.word()!=0)throw Error("unsupported bytecode flags");
 auto count=r.dword();if(!count||count>kMaxInstructions)throw Error("invalid instruction count");
 std::vector<Instruction>c;c.reserve(count);
 for(std::uint32_t n=0;n<count;n++){auto raw=r.byte();Instruction i{static_cast<Op>(raw),{}};switch(i.op){case Op::PushString:case Op::Load:case Op::Store:i.text=r.text();break;case Op::PushInt:i.number=std::bit_cast<std::int64_t>(r.qword());break;case Op::Concat:case Op::Print:case Op::AddInt:case Op::Halt:break;default:throw Error("unknown opcode");}c.push_back(std::move(i));}
 if(!r.done())throw Error("trailing bytecode data");if(c.back().op!=Op::Halt)throw Error("missing HALT");for(std::size_t i=0;i+1<c.size();++i)if(c[i].op==Op::Halt)throw Error("HALT is only valid as the final instruction");return c;
}
using Value=std::variant<std::string,std::int64_t>;
std::string show(const Value&v){if(auto s=std::get_if<std::string>(&v))return *s;return std::to_string(std::get<std::int64_t>(v));}
void execute(const std::vector<Instruction>&c){
 std::vector<Value>stack;std::unordered_map<std::string,Value>vars;
 auto pop=[&](){if(stack.empty())throw Error("VM stack underflow");auto v=std::move(stack.back());stack.pop_back();return v;};
 for(const auto&i:c)switch(i.op){
  case Op::PushString:stack.emplace_back(i.text);break;case Op::PushInt:stack.emplace_back(i.number);break;
  case Op::Load:{auto it=vars.find(i.text);if(it==vars.end())throw Error("undefined variable: "+i.text);stack.push_back(it->second);break;}
  case Op::Store:vars[i.text]=pop();break;
  case Op::Concat:{auto rhs=pop();auto lhs=pop();auto a=show(lhs),b=show(rhs);if(a.size()+b.size()>kMaxStringBytes)throw Error("concatenated string too large");stack.emplace_back(a+b);break;}
  case Op::AddInt:{auto rhs=pop();auto lhs=pop();auto* r=std::get_if<std::int64_t>(&rhs);auto* l=std::get_if<std::int64_t>(&lhs);if(!l||!r)throw Error("ADD_INT expects integer operands");if((*r>0&&*l>std::numeric_limits<std::int64_t>::max()-*r)||(*r<0&&*l<std::numeric_limits<std::int64_t>::min()-*r))throw Error("integer addition overflow");stack.emplace_back(*l+*r);break;}
  case Op::Print:std::cout<<show(pop())<<'\n';break;case Op::Halt:return;
 }
 throw Error("program ended without HALT");
}
std::string read_source(const fs::path&p){std::ifstream f(p,std::ios::binary);if(!f)throw Error("cannot open source file");f.seekg(0,std::ios::end);auto n=f.tellg();if(n<0||static_cast<std::uint64_t>(n)>kMaxSourceBytes)throw Error("source exceeds size limit");std::string s(static_cast<std::size_t>(n),'\0');f.seekg(0);if(!s.empty()&&!f.read(s.data(),static_cast<std::streamsize>(s.size())))throw Error("source read failed");return s;}
void write_binary(const fs::path&p,const std::vector<std::uint8_t>&b){auto tmp=p;tmp+=".tmp";{std::ofstream f(tmp,std::ios::binary|std::ios::trunc);if(!f)throw Error("cannot create output");f.write(reinterpret_cast<const char*>(b.data()),static_cast<std::streamsize>(b.size()));f.flush();if(!f)throw Error("binary write failed");}std::error_code ec;fs::rename(tmp,p,ec);if(ec){fs::remove(tmp);throw Error("atomic output rename failed: "+ec.message());}}
}
int main(int argc,char**argv){
 try{
  if(argc!=3){std::cerr<<"SUPYC 0.1 bootstrap\nUsage: supyc check file.supy | supyc build file.supy | supyc run file.spb\n";return 2;}
  std::string cmd=argv[1];fs::path p=argv[2];
  if(cmd=="check"){
   if(p.extension()!=".supy")throw supy::Error("source file must use .supy extension");
   auto src=supy::read_source(p);
   supy::SourceText source(1,p.string(),std::move(src));
   supy::DiagnosticBag diagnostics;
   auto tokens=supy::Lexer(source,diagnostics).scan();
   auto program=supy::Parser(source,tokens,diagnostics).parse();
   supy::SemanticAnalyzer(diagnostics).analyze(program);
   for(const auto& d:diagnostics.all()){
    const auto loc=source.locate(d.span.begin);
    const char* level=d.severity==supy::DiagnosticSeverity::Error?"error":"warning";
    std::cerr<<source.name()<<":"<<loc.line<<":"<<loc.column<<": "<<level<<"["<<d.code<<"]: "<<d.message<<'\n';
   }
   if(diagnostics.has_errors())return 1;
   std::cout<<"SUPY check passed ("<<program.statements.size()<<" statements)\n";
   return 0;
  }
  if(cmd=="build"){
   if(p.extension()!=".supy")throw supy::Error("source file must use .supy extension");
   auto src=supy::read_source(p);
   supy::SourceText source(1,p.string(),std::move(src));
   supy::DiagnosticBag diagnostics;
   auto tokens=supy::Lexer(source,diagnostics).scan();
   auto program=supy::Parser(source,tokens,diagnostics).parse();
   supy::SemanticAnalyzer(diagnostics).analyze(program);
   for(const auto& d:diagnostics.all()){
    const auto loc=source.locate(d.span.begin);
    const char* level=d.severity==supy::DiagnosticSeverity::Error?"error":"warning";
    std::cerr<<source.name()<<":"<<loc.line<<":"<<loc.column<<": "<<level<<"["<<d.code<<"]: "<<d.message<<'\n';
   }
   if(diagnostics.has_errors())return 1;
   auto code=supy::compile_program(program);
   auto bytes=supy::encode(code);
   auto out=p;out.replace_extension(".spb");
   supy::write_binary(out,bytes);
   std::cout<<"Built "<<out.string()<<" ("<<bytes.size()<<" bytes)\n";
   return 0;
  }
  if(cmd=="run"){if(p.extension()!=".spb")throw supy::Error("bytecode file must use .spb extension");std::ifstream f(p,std::ios::binary);if(!f)throw supy::Error("cannot open binary");f.seekg(0,std::ios::end);auto n=f.tellg();if(n<0||static_cast<std::uint64_t>(n)>supy::kMaxFileBytes)throw supy::Error("binary exceeds size limit");std::vector<std::uint8_t>b(static_cast<std::size_t>(n));f.seekg(0);if(!b.empty()&&!f.read(reinterpret_cast<char*>(b.data()),static_cast<std::streamsize>(b.size())))throw supy::Error("binary read failed");supy::execute(supy::decode(b));return 0;}
  std::cerr<<"unknown command\n";return 2;
 }catch(const std::exception&e){std::cerr<<"SUPY error: "<<e.what()<<'\n';return 1;}
}