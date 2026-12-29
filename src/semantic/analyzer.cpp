#include "supy/semantic/analyzer.hpp"
#include <string>
#include <unordered_map>
#include <vector>
namespace supy {
SemanticAnalyzer::SemanticAnalyzer(DiagnosticBag& diagnostics) noexcept : diagnostics_(diagnostics) {}
void SemanticAnalyzer::analyze(const Program& program) {
    using Scope = std::unordered_map<std::string, ValueType>;
    std::vector<Scope> scopes(1);
    const auto lookup = [&](const std::string& name) -> ValueType {
        for (auto it=scopes.rbegin(); it!=scopes.rend(); ++it) {
            const auto found=it->find(name); if(found!=it->end()) return found->second;
        }
        return ValueType::Unknown;
    };
    const auto infer = [&](const auto& self, const Expression& e) -> ValueType {
        switch(e.kind) {
            case Expression::Kind::String: e.inferred_type=ValueType::String; return e.inferred_type;
            case Expression::Kind::Integer: e.inferred_type=ValueType::Integer; return e.inferred_type;
            case Expression::Kind::Boolean: e.inferred_type=ValueType::Boolean; return e.inferred_type;
            case Expression::Kind::Name: {
                const auto t=lookup(e.string_value);
                if(t==ValueType::Unknown) diagnostics_.error("E3001","use of undeclared variable '"+e.string_value+"'",e.span);
                e.inferred_type=t; return t;
            }
            case Expression::Kind::Length: {
                if(!e.left) return ValueType::Unknown;
                const auto t=self(self,*e.left);
                if(t!=ValueType::String && t!=ValueType::Unknown) {
                    diagnostics_.error("E3004","len() expects a string argument",e.span); e.inferred_type=ValueType::Unknown;
                } else e.inferred_type=t==ValueType::Unknown?ValueType::Unknown:ValueType::Integer;
                return e.inferred_type;
            }
            case Expression::Kind::Add: {
                if(!e.left||!e.right) return ValueType::Unknown;
                const auto l=self(self,*e.left), r=self(self,*e.right);
                if(l==ValueType::Unknown||r==ValueType::Unknown) e.inferred_type=ValueType::Unknown;
                else if(l!=r) { diagnostics_.error("E3003","operator '+' requires two values of the same type",e.span); e.inferred_type=ValueType::Unknown; }
                else if(l==ValueType::Boolean) { diagnostics_.error("E3005","operator '+' does not accept booleans",e.span); e.inferred_type=ValueType::Unknown; }
                else e.inferred_type=l;
                return e.inferred_type;
            }
            case Expression::Kind::Equal:
            case Expression::Kind::Less:
            case Expression::Kind::Greater: {
                if(!e.left||!e.right) return ValueType::Unknown;
                const auto l=self(self,*e.left), r=self(self,*e.right);
                if(l!=ValueType::Unknown && r!=ValueType::Unknown) {
                    const bool allowed=e.kind==Expression::Kind::Equal ? l==r : (l==ValueType::Integer && r==ValueType::Integer);
                    if(!allowed) diagnostics_.error("E3006","comparison operands have incompatible types",e.span);
                }
                e.inferred_type=ValueType::Boolean; return e.inferred_type;
            }
        }
        return ValueType::Unknown;
    };
    const auto analyze_statements = [&](const auto& self, const std::vector<Statement>& statements) -> void {
        for(const auto& s:statements) {
            const auto t=s.expression?infer(infer,*s.expression):ValueType::Unknown;
            if(s.kind==Statement::Kind::Let) {
                bool already_declared=false;
                for(const auto& scope:scopes) if(scope.contains(s.name)) { already_declared=true; break; }
                if(already_declared) diagnostics_.error("E3002","variable '"+s.name+"' is already declared in an enclosing scope",s.span);
                else scopes.back().emplace(s.name,t);
            } else if(s.kind==Statement::Kind::Set) {
                bool declared=false;
                for(auto it=scopes.rbegin();it!=scopes.rend();++it) {
                    const auto found=it->find(s.name);
                    if(found!=it->end()) { declared=true; if(found->second!=t && t!=ValueType::Unknown) diagnostics_.error("E3009","assignment changes the variable type",s.span); break; }
                }
                if(!declared) diagnostics_.error("E3010","assignment to undeclared variable '"+s.name+"'",s.span);
            } else if(s.kind==Statement::Kind::If) {
                if(t!=ValueType::Boolean && t!=ValueType::Unknown)
                    diagnostics_.error("E3007","if condition must be boolean",s.expression->span);
                scopes.emplace_back(); self(self,s.then_body); scopes.pop_back();
                scopes.emplace_back(); self(self,s.else_body); scopes.pop_back();
            } else if(s.kind==Statement::Kind::While) {
                if(t!=ValueType::Boolean && t!=ValueType::Unknown)
                    diagnostics_.error("E3008","while condition must be boolean",s.expression->span);
                scopes.emplace_back(); self(self,s.while_body); scopes.pop_back();
            }
        }
    };
    analyze_statements(analyze_statements,program.statements);
}
}