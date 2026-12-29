#include "supy/compiler/bytecode_generator.hpp"
#include "supy/core/error.hpp"
#include <string>
#include <vector>
namespace supy {
namespace {
void compile_expression(const Expression& e,std::vector<Instruction>& c){
 switch(e.kind){
  case Expression::Kind::String:c.push_back({Op::PushString,e.string_value});return;
  case Expression::Kind::Integer:c.push_back({Op::PushInt,{},e.integer_value});return;
  case Expression::Kind::Boolean:c.push_back({Op::PushBool,{},e.boolean_value?1:0});return;
  case Expression::Kind::Name:c.push_back({Op::Load,e.string_value});return;
  case Expression::Kind::Length:if(!e.left)throw Error("incomplete len expression");compile_expression(*e.left,c);c.push_back({Op::StringLength,{}});return;
  case Expression::Kind::Add:if(!e.left||!e.right)throw Error("incomplete addition expression");compile_expression(*e.left,c);compile_expression(*e.right,c);c.push_back({e.inferred_type==ValueType::Integer?Op::AddInt:Op::Concat,{}});return;
  case Expression::Kind::Equal:case Expression::Kind::Less:case Expression::Kind::Greater:
   if(!e.left||!e.right)throw Error("incomplete comparison");compile_expression(*e.left,c);compile_expression(*e.right,c);
   c.push_back({e.kind==Expression::Kind::Equal?Op::Equal:(e.kind==Expression::Kind::Less?Op::LessInt:Op::GreaterInt),{}});return;
 }
 throw Error("unsupported expression kind");
}
void compile_statements(const std::vector<Statement>& ss,std::vector<Instruction>& c){
 for(const auto& s:ss){
  if(!s.expression)throw Error("statement has no expression");
  if(s.kind==Statement::Kind::If){
   compile_expression(*s.expression,c);const auto jf=c.size();c.push_back({Op::JumpIfFalse,{},0});
   compile_statements(s.then_body,c);
   if(!s.else_body.empty()){const auto j=c.size();c.push_back({Op::Jump,{},0});c[jf].number=static_cast<std::int64_t>(c.size());compile_statements(s.else_body,c);c[j].number=static_cast<std::int64_t>(c.size());}
   else c[jf].number=static_cast<std::int64_t>(c.size());
  } else if(s.kind==Statement::Kind::While) {
   const auto start=c.size();
   compile_expression(*s.expression,c);
   const auto exit_jump=c.size(); c.push_back({Op::JumpIfFalse,{},0});
   compile_statements(s.while_body,c);
   c.push_back({Op::Jump,{},static_cast<std::int64_t>(start)});
   c[exit_jump].number=static_cast<std::int64_t>(c.size());
  } else {
   compile_expression(*s.expression,c);
   if(s.kind==Statement::Kind::Let || s.kind==Statement::Kind::Set)
    c.push_back({Op::Store,s.name});
   else
    c.push_back({Op::Print,{}});
  }
  if(c.size()>=kMaxInstructions)throw Error("too many instructions");
 }
}
}
std::vector<Instruction> compile_program(const Program& p){std::vector<Instruction> c;compile_statements(p.statements,c);c.push_back({Op::Halt,{}});return c;}
}