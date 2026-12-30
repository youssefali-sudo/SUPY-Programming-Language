#include "supy/compiler/bytecode_generator.hpp"
#include "supy/core/error.hpp"
#include <string>
#include <unordered_map>
#include <vector>
namespace supy {
namespace {
using Targets = std::unordered_map<std::string,std::size_t>;
void compile_expression(const Expression& e,std::vector<Instruction>& c,const std::string& scope){
 switch(e.kind){
  case Expression::Kind::String:c.push_back({Op::PushString,e.string_value});return;
  case Expression::Kind::Integer:c.push_back({Op::PushInt,{},e.integer_value});return;
  case Expression::Kind::Boolean:c.push_back({Op::PushBool,{},e.boolean_value?1:0});return;
  case Expression::Kind::Name:c.push_back({Op::Load,scope+e.string_value});return;
  case Expression::Kind::Call:
   for(const auto& argument:e.arguments) {
    if(!argument)throw Error("incomplete function argument");
    compile_expression(*argument,c,scope);
   }
   if(e.arguments.size()>kMaxInstructions)throw Error("too many function arguments");
   c.push_back({Op::Call,e.string_value,static_cast<std::int64_t>(e.arguments.size())});return;
  case Expression::Kind::Length:if(!e.left)throw Error("incomplete len expression");compile_expression(*e.left,c,scope);c.push_back({Op::StringLength,{}});return;
  case Expression::Kind::Negate:if(!e.left)throw Error("incomplete unary negation");compile_expression(*e.left,c,scope);c.push_back({Op::NegateInt,{}});return;
  case Expression::Kind::Not:if(!e.left)throw Error("incomplete logical not");compile_expression(*e.left,c,scope);c.push_back({Op::Not,{}});return;
  case Expression::Kind::Subtract:
  case Expression::Kind::Multiply:
  case Expression::Kind::Divide:
  case Expression::Kind::Modulo:
  case Expression::Kind::Add: {
   if(!e.left||!e.right)throw Error("incomplete addition expression");
   compile_expression(*e.left,c,scope);
   compile_expression(*e.right,c,scope);
   const auto op=e.kind==Expression::Kind::Subtract?Op::SubInt:(e.kind==Expression::Kind::Multiply?Op::MulInt:(e.kind==Expression::Kind::Divide?Op::DivInt:(e.kind==Expression::Kind::Modulo?Op::ModInt:(e.inferred_type==ValueType::Integer?Op::AddInt:(e.inferred_type==ValueType::String?Op::Concat:Op::AddDynamic)))));
   c.push_back({op,{}});return;
  }
  case Expression::Kind::Equal:
  case Expression::Kind::NotEqual:
  case Expression::Kind::Less:
  case Expression::Kind::LessEqual:
  case Expression::Kind::Greater:
  case Expression::Kind::GreaterEqual: {
   if(!e.left||!e.right)throw Error("incomplete comparison");
   compile_expression(*e.left,c,scope);
   compile_expression(*e.right,c,scope);
   c.push_back({e.kind==Expression::Kind::Equal?Op::Equal:(e.kind==Expression::Kind::NotEqual?Op::NotEqual:(e.kind==Expression::Kind::Less?Op::LessInt:(e.kind==Expression::Kind::LessEqual?Op::LessEqualInt:(e.kind==Expression::Kind::Greater?Op::GreaterInt:Op::GreaterEqualInt)))),{}});
   return;
  }
 }
 throw Error("unsupported expression kind");
}
void compile_statements(const std::vector<Statement>& ss,std::vector<Instruction>& c,const std::string& scope){
 for(const auto& s:ss){
  if(s.kind==Statement::Kind::Function)continue;
  if(!s.expression)throw Error("statement has no expression");
  if(s.kind==Statement::Kind::If){
   compile_expression(*s.expression,c,scope);const auto jf=c.size();c.push_back({Op::JumpIfFalse,{},0});
   compile_statements(s.then_body,c,scope);
   if(!s.else_body.empty()){const auto j=c.size();c.push_back({Op::Jump,{},0});c[jf].number=static_cast<std::int64_t>(c.size());compile_statements(s.else_body,c,scope);c[j].number=static_cast<std::int64_t>(c.size());}
   else c[jf].number=static_cast<std::int64_t>(c.size());
  } else if(s.kind==Statement::Kind::While) {
   const auto start=c.size();compile_expression(*s.expression,c,scope);
   const auto exit_jump=c.size();c.push_back({Op::JumpIfFalse,{},0});
   compile_statements(s.while_body,c,scope);
   c.push_back({Op::Jump,{},static_cast<std::int64_t>(start)});
   c[exit_jump].number=static_cast<std::int64_t>(c.size());
  } else if(s.kind==Statement::Kind::Return) {
   compile_expression(*s.expression,c,scope);c.push_back({Op::Return,{}});
  } else {
   compile_expression(*s.expression,c,scope);
   if(s.kind==Statement::Kind::Let||s.kind==Statement::Kind::Set)
    c.push_back({Op::Store,scope+s.name});
   else c.push_back({Op::Print,{}});
  }
  if(c.size()>=kMaxInstructions)throw Error("too many instructions");
 }
}
}
std::vector<Instruction> compile_program(const Program& p){
 std::vector<Instruction> c;
 compile_statements(p.statements,c,"$main$");
 const auto skip_functions=c.size();c.push_back({Op::Jump,{},0});
 for(const auto& s:p.statements){
  if(s.kind!=Statement::Kind::Function)continue;
  const auto scope="$fn$"+s.name+"$";
  c.push_back({Op::Function,s.name,static_cast<std::int64_t>(s.parameters.size())});
  for(auto parameter=s.parameters.rbegin();parameter!=s.parameters.rend();++parameter)
   c.push_back({Op::Store,scope+parameter->name});
  compile_statements(s.function_body,c,scope);
  c.push_back({Op::PushInt,{},0});
  c.push_back({Op::Return,{}});
  if(c.size()>=kMaxInstructions)throw Error("too many instructions");
 }
 c[skip_functions].number=static_cast<std::int64_t>(c.size());
 c.push_back({Op::Halt,{}});
 return c;
}
}