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
#include "supy/bytecode/bytecode.hpp"
#include "supy/core/error.hpp"
#include "supy/lexer/lexer.hpp"
#include "supy/vm/vm.hpp"
#include "supy/semantic/analyzer.hpp"
#include "supy/syntax/parser.hpp"

namespace fs = std::filesystem;
namespace supy {
constexpr std::size_t kMaxSourceBytes=8U*1024U*1024U;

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