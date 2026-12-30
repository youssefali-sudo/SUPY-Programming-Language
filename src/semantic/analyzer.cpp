#include "supy/semantic/analyzer.hpp"
#include <string>
#include <unordered_map>
#include <vector>
namespace supy {
SemanticAnalyzer::SemanticAnalyzer(DiagnosticBag& diagnostics) noexcept : diagnostics_(diagnostics) {}
void SemanticAnalyzer::analyze(const Program& program) {
    using Scope = std::unordered_map<std::string, ValueType>;
    std::unordered_map<std::string, ValueType> function_types;
    std::unordered_map<std::string, const Statement*> functions;
    const auto quick_type = [&](const auto& self,const Expression& e)->ValueType {
        switch(e.kind) {
            case Expression::Kind::Integer: return ValueType::Integer;
            case Expression::Kind::String: return ValueType::String;
            case Expression::Kind::Boolean: return ValueType::Boolean;
            case Expression::Kind::Length: return e.left && self(self,*e.left)==ValueType::String ? ValueType::Integer : ValueType::Unknown;
            case Expression::Kind::Negate: return e.left && self(self,*e.left)==ValueType::Integer ? ValueType::Integer : ValueType::Unknown;
            case Expression::Kind::Not: return e.left && self(self,*e.left)==ValueType::Boolean ? ValueType::Boolean : ValueType::Unknown;
            case Expression::Kind::Add:
            case Expression::Kind::Subtract:
            case Expression::Kind::Multiply:
            case Expression::Kind::Divide:
            case Expression::Kind::Modulo: {
                if(!e.left||!e.right) return ValueType::Unknown;
                const auto l=self(self,*e.left),r=self(self,*e.right);
                if(e.kind==Expression::Kind::Add) return l==r && (l==ValueType::Integer||l==ValueType::String) ? l : ValueType::Unknown;
                return l==ValueType::Integer && r==ValueType::Integer ? ValueType::Integer : ValueType::Unknown;
            }
            case Expression::Kind::Equal:
            case Expression::Kind::NotEqual:
            case Expression::Kind::Less:
            case Expression::Kind::LessEqual:
            case Expression::Kind::Greater:
            case Expression::Kind::GreaterEqual: return ValueType::Boolean;
            case Expression::Kind::Call: {
                const auto it=function_types.find(e.string_value);
                return it==function_types.end()?ValueType::Unknown:it->second;
            }
            default: return ValueType::Unknown;
        }
    };
    for (const auto& s : program.statements) {
        if (s.kind != Statement::Kind::Function) continue;
        if (functions.contains(s.name)) diagnostics_.error("E3011", "duplicate function '" + s.name + "'", s.span);
        else functions.emplace(s.name, &s);
        for (const auto& item : s.function_body) {
            if (item.kind == Statement::Kind::Return && item.expression) {
                function_types[s.name] = quick_type(quick_type,*item.expression);
                break;
            }
        }
    }
    for(std::size_t pass=0;pass<functions.size();++pass) {
        for(const auto& entry:functions) {
            for(const auto& item:entry.second->function_body) {
                if(item.kind==Statement::Kind::Return && item.expression) {
                    const auto inferred=quick_type(quick_type,*item.expression);
                    if(inferred!=ValueType::Unknown) function_types[entry.first]=inferred;
                    break;
                }
            }
        }
    }
    const auto analyze_body = [&](const auto& self, const std::vector<Statement>& statements,
                                  std::vector<Scope>& scopes, bool in_function) -> void {
        const auto lookup = [&](const std::string& name) -> ValueType {
            for (auto it = scopes.rbegin(); it != scopes.rend(); ++it) {
                const auto found = it->find(name);
                if (found != it->end()) return found->second;
            }
            return ValueType::Unknown;
        };
        const auto infer = [&](const auto& recurse, const Expression& e) -> ValueType {
            switch (e.kind) {
                case Expression::Kind::String: e.inferred_type=ValueType::String; return e.inferred_type;
                case Expression::Kind::Integer: e.inferred_type=ValueType::Integer; return e.inferred_type;
                case Expression::Kind::Boolean: e.inferred_type=ValueType::Boolean; return e.inferred_type;
                case Expression::Kind::Name: {
                    bool declared=false;
                    for(auto it=scopes.rbegin();it!=scopes.rend();++it)
                        if(it->contains(e.string_value)){declared=true;break;}
                    const auto t=lookup(e.string_value);
                    if(!declared) diagnostics_.error("E3001","use of undeclared variable '"+e.string_value+"'",e.span);
                    e.inferred_type=t; return t;
                }
                case Expression::Kind::Call: {
                    for(const auto& argument:e.arguments)
                        if(argument) (void)recurse(recurse,*argument);
                    const auto it=functions.find(e.string_value);
                    if(it==functions.end()) {
                        diagnostics_.error("E3012","call to undefined function '"+e.string_value+"'",e.span);
                    } else if(e.arguments.size()!=it->second->parameters.size()) {
                        diagnostics_.error("E3021","function '"+e.string_value+"' expects "+
                            std::to_string(it->second->parameters.size())+" argument(s), got "+
                            std::to_string(e.arguments.size()),e.span);
                    }
                    e.inferred_type=function_types.contains(e.string_value)?function_types[e.string_value]:ValueType::Unknown;
                    return e.inferred_type;
                }
                case Expression::Kind::Negate: {
                    if(!e.left) return ValueType::Unknown;
                    const auto t=recurse(recurse,*e.left);
                    if(t!=ValueType::Integer && t!=ValueType::Unknown) diagnostics_.error("E3016","unary '-' expects an integer operand",e.span);
                    e.inferred_type=t==ValueType::Unknown?ValueType::Unknown:ValueType::Integer; return e.inferred_type;
                }
                case Expression::Kind::Not: {
                    if(!e.left) return ValueType::Unknown;
                    const auto t=recurse(recurse,*e.left);
                    if(t!=ValueType::Boolean && t!=ValueType::Unknown) diagnostics_.error("E3017","'not' expects a boolean operand",e.span);
                    e.inferred_type=t==ValueType::Unknown?ValueType::Unknown:ValueType::Boolean; return e.inferred_type;
                }
                case Expression::Kind::Length: {
                    if(!e.left) return ValueType::Unknown;
                    const auto t=recurse(recurse,*e.left);
                    if(t!=ValueType::String && t!=ValueType::Unknown) {
                        diagnostics_.error("E3004","len() expects a string argument",e.span); e.inferred_type=ValueType::Unknown;
                    } else e.inferred_type=t==ValueType::Unknown?ValueType::Unknown:ValueType::Integer;
                    return e.inferred_type;
                }
                case Expression::Kind::Add:
                case Expression::Kind::Subtract:
                case Expression::Kind::Multiply:
                case Expression::Kind::Divide:
                case Expression::Kind::Modulo: {
                    if(!e.left||!e.right) return ValueType::Unknown;
                    const auto l=recurse(recurse,*e.left), r=recurse(recurse,*e.right);
                    if(l==ValueType::Unknown||r==ValueType::Unknown) e.inferred_type=ValueType::Unknown;
                    else if(e.kind==Expression::Kind::Add && l==r && (l==ValueType::Integer||l==ValueType::String)) e.inferred_type=l;
                    else if(l==ValueType::Integer && r==ValueType::Integer) e.inferred_type=ValueType::Integer;
                    else { diagnostics_.error("E3003","arithmetic operator requires integer operands (or two strings for '+')",e.span); e.inferred_type=ValueType::Unknown; }
                    return e.inferred_type;
                }
                case Expression::Kind::Equal:
                case Expression::Kind::NotEqual:
                case Expression::Kind::Less:
                case Expression::Kind::LessEqual:
                case Expression::Kind::Greater:
                case Expression::Kind::GreaterEqual: {
                    if(!e.left||!e.right) return ValueType::Unknown;
                    const auto l=recurse(recurse,*e.left), r=recurse(recurse,*e.right);
                    if(l!=ValueType::Unknown && r!=ValueType::Unknown) {
                        const bool allowed=(e.kind==Expression::Kind::Equal || e.kind==Expression::Kind::NotEqual) ? l==r : (l==ValueType::Integer && r==ValueType::Integer);
                        if(!allowed) diagnostics_.error("E3006","comparison operands have incompatible types",e.span);
                    }
                    e.inferred_type=ValueType::Boolean; return e.inferred_type;
                }
            }
            return ValueType::Unknown;
        };
        for (const auto& s : statements) {
            if (s.kind == Statement::Kind::Function) {
                if(in_function) diagnostics_.error("E3013","nested function declarations are not supported",s.span);
                continue;
            }
            const auto t=s.expression?infer(infer,*s.expression):ValueType::Unknown;
            if(s.kind==Statement::Kind::Let) {
                bool exists=false;
                for(const auto& scope:scopes) if(scope.contains(s.name)) { exists=true; break; }
                if(exists) diagnostics_.error("E3002","variable '"+s.name+"' is already declared in an enclosing scope",s.span);
                else scopes.back().emplace(s.name,t);
            } else if(s.kind==Statement::Kind::Set) {
                bool found_name=false;
                for(auto it=scopes.rbegin();it!=scopes.rend();++it) {
                    const auto found=it->find(s.name);
                    if(found!=it->end()) { found_name=true; if(found->second!=t && t!=ValueType::Unknown) diagnostics_.error("E3009","assignment changes the variable type",s.span); break; }
                }
                if(!found_name) diagnostics_.error("E3010","assignment to undeclared variable '"+s.name+"'",s.span);
            } else if(s.kind==Statement::Kind::If) {
                if(t!=ValueType::Boolean && t!=ValueType::Unknown) diagnostics_.error("E3007","if condition must be boolean",s.expression->span);
                scopes.emplace_back(); self(self,s.then_body,scopes,in_function); scopes.pop_back();
                scopes.emplace_back(); self(self,s.else_body,scopes,in_function); scopes.pop_back();
            } else if(s.kind==Statement::Kind::While) {
                if(t!=ValueType::Boolean && t!=ValueType::Unknown) diagnostics_.error("E3008","while condition must be boolean",s.expression->span);
                scopes.emplace_back(); self(self,s.while_body,scopes,in_function); scopes.pop_back();
            } else if(s.kind==Statement::Kind::Return) {
                if(!in_function) diagnostics_.error("E3014","return is only valid inside a function",s.span);
            }
        }
    };
    const auto reject_nested_functions = [&](const auto& self,const std::vector<Statement>& body,bool top_level)->void {
        for(const auto& s:body) {
            if(s.kind==Statement::Kind::Function && !top_level)
                diagnostics_.error("E3013","function declarations are only allowed at the top level",s.span);
            self(self,s.then_body,false); self(self,s.else_body,false); self(self,s.while_body,false);
        }
    };
    reject_nested_functions(reject_nested_functions,program.statements,true);
    std::vector<Scope> main_scopes(1);
    analyze_body(analyze_body,program.statements,main_scopes,false);
    for(const auto& entry:functions) {
        std::vector<Scope> local_scopes(1);
        for(const auto& parameter:entry.second->parameters) {
            if(local_scopes.front().contains(parameter.name)) {
                diagnostics_.error("E3020","duplicate parameter '"+parameter.name+"' in function '"+entry.first+"'",parameter.span);
            } else {
                local_scopes.front().emplace(parameter.name,ValueType::Unknown);
            }
        }
        const auto always_returns = [&](const auto& self,const std::vector<Statement>& body)->bool {
            for(const auto& s:body) {
                if(s.kind==Statement::Kind::Return) return true;
                if(s.kind==Statement::Kind::If && !s.else_body.empty() &&
                   self(self,s.then_body) && self(self,s.else_body)) return true;
            }
            return false;
        };
        if(!always_returns(always_returns,entry.second->function_body))
            diagnostics_.error("E3015","function '"+entry.first+"' must return a value on every control-flow path",entry.second->span);
        analyze_body(analyze_body,entry.second->function_body,local_scopes,true);
    }
}
}