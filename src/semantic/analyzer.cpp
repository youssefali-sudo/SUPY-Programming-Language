#include "supy/semantic/analyzer.hpp"
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
namespace supy {
SemanticAnalyzer::SemanticAnalyzer(DiagnosticBag& diagnostics) noexcept : diagnostics_(diagnostics) {}
void SemanticAnalyzer::analyze(const Program& program) {
    using Scope = std::unordered_map<std::string, ValueType>;
    std::unordered_map<std::string, ValueType> function_types;
    std::unordered_map<std::string, const Statement*> functions;
    const std::unordered_set<std::string> supported_modules={"strings","math","numeric","encoding","validation","time","hash"};
    std::unordered_set<std::string> imported_modules;
    for(const auto& statement:program.statements) if(statement.kind==Statement::Kind::Import) {
        if(!supported_modules.contains(statement.name))
            diagnostics_.error("E3020","unknown standard module '"+statement.name+"'",statement.span);
        else if(!imported_modules.insert(statement.name).second)
            diagnostics_.error("E3021","module '"+statement.name+"' is imported more than once",statement.span);
    }
    const std::unordered_map<std::string,std::vector<ValueType>> native_arguments={
        {"strings.trim",{ValueType::String}},
        {"strings.replace_all",{ValueType::String,ValueType::String,ValueType::String}},
        {"math.gcd",{ValueType::Integer,ValueType::Integer}},
        {"numeric.parse_i64",{ValueType::String}},
        {"encoding.valid_utf8",{ValueType::String}},
        {"validation.identifier",{ValueType::String}},
        {"validation.ascii_digits",{ValueType::String}},
        {"time.unix_millis",{}},
        {"hash.fnv1a64",{ValueType::String}}
    };
    const std::unordered_map<std::string,ValueType> native_returns={
        {"strings.trim",ValueType::String},{"strings.replace_all",ValueType::String},
        {"math.gcd",ValueType::Integer},{"numeric.parse_i64",ValueType::Integer},
        {"encoding.valid_utf8",ValueType::Boolean},{"validation.identifier",ValueType::Boolean},
        {"validation.ascii_digits",ValueType::Boolean},{"time.unix_millis",ValueType::Integer},
        {"hash.fnv1a64",ValueType::Integer}
    };
    const auto quick_type = [&](const auto& self,const Expression& e)->ValueType {
        switch(e.kind) {
            case Expression::Kind::Integer: return ValueType::Integer;
            case Expression::Kind::String: return ValueType::String;
            case Expression::Kind::Boolean: return ValueType::Boolean;
            case Expression::Kind::Length: return e.left && self(self,*e.left)==ValueType::String ? ValueType::Integer : ValueType::Unknown;
            case Expression::Kind::Add: {
                if(!e.left||!e.right) return ValueType::Unknown;
                const auto l=self(self,*e.left),r=self(self,*e.right);
                return l==r && (l==ValueType::Integer||l==ValueType::String) ? l : ValueType::Unknown;
            }
            case Expression::Kind::Subtract: case Expression::Kind::Multiply:
            case Expression::Kind::Divide: case Expression::Kind::Modulo:
                return ValueType::Integer;
            case Expression::Kind::Negate: return ValueType::Integer;
            case Expression::Kind::Equal:
            case Expression::Kind::Less:
            case Expression::Kind::Greater: return ValueType::Boolean;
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
                    ValueType t=ValueType::Unknown;
                    bool declared=false;
                    for(auto it=scopes.rbegin();it!=scopes.rend();++it) {
                        const auto found=it->find(e.string_value);
                        if(found!=it->end()) { t=found->second; declared=true; break; }
                    }
                    if(!declared) diagnostics_.error("E3001","use of undeclared variable '"+e.string_value+"'",e.span);
                    e.inferred_type=t; return t;
                }
                case Expression::Kind::Call: {
                    const auto native=native_arguments.find(e.string_value);
                    if(native!=native_arguments.end()) {
                        const auto dot=e.string_value.find('.');
                        const auto module=e.string_value.substr(0,dot);
                        if(!imported_modules.contains(module))
                            diagnostics_.error("E3022","module '"+module+"' must be imported with 'use "+module+"'",e.span);
                        if(e.arguments.size()!=native->second.size())
                            diagnostics_.error("E3023","native function '"+e.string_value+"' expects "+
                                std::to_string(native->second.size())+" argument(s)",e.span);
                        for(std::size_t i=0;i<e.arguments.size();++i) {
                            const auto actual=e.arguments[i]?recurse(recurse,*e.arguments[i]):ValueType::Unknown;
                            if(i<native->second.size() && actual!=ValueType::Unknown && actual!=native->second[i])
                                diagnostics_.error("E3024","argument type mismatch for '"+e.string_value+"'",e.span);
                        }
                        e.inferred_type=native_returns.at(e.string_value);
                        return e.inferred_type;
                    }
                    const auto it=functions.find(e.string_value);
                    if(it==functions.end()) diagnostics_.error("E3012","call to undefined function '"+e.string_value+"'",e.span);
                    else if(e.arguments.size()!=it->second->parameters.size())
                        diagnostics_.error("E3016","function '"+e.string_value+"' expects "+
                            std::to_string(it->second->parameters.size())+" argument(s), got "+
                            std::to_string(e.arguments.size()),e.span);
                    for(const auto& argument:e.arguments) if(argument) (void)recurse(recurse,*argument);
                    e.inferred_type=function_types.contains(e.string_value)?function_types[e.string_value]:ValueType::Unknown;
                    return e.inferred_type;
                }
                case Expression::Kind::Length: {
                    if(!e.left) return ValueType::Unknown;
                    const auto t=recurse(recurse,*e.left);
                    if(t!=ValueType::String && t!=ValueType::Unknown) {
                        diagnostics_.error("E3004","len() expects a string argument",e.span); e.inferred_type=ValueType::Unknown;
                    } else e.inferred_type=t==ValueType::Unknown?ValueType::Unknown:ValueType::Integer;
                    return e.inferred_type;
                }
                case Expression::Kind::Add: {
                    if(!e.left||!e.right) return ValueType::Unknown;
                    const auto l=recurse(recurse,*e.left), r=recurse(recurse,*e.right);
                    if(l==ValueType::Unknown||r==ValueType::Unknown) e.inferred_type=ValueType::Unknown;
                    else if(l!=r) { diagnostics_.error("E3003","operator '+' requires two values of the same type",e.span); e.inferred_type=ValueType::Unknown; }
                    else if(l==ValueType::Boolean) { diagnostics_.error("E3005","operator '+' does not accept booleans",e.span); e.inferred_type=ValueType::Unknown; }
                    else e.inferred_type=l;
                    return e.inferred_type;
                }
                case Expression::Kind::Subtract: case Expression::Kind::Multiply:
                case Expression::Kind::Divide: case Expression::Kind::Modulo: {
                    if(!e.left||!e.right) return ValueType::Unknown;
                    const auto l=recurse(recurse,*e.left), r=recurse(recurse,*e.right);
                    if((l!=ValueType::Integer&&l!=ValueType::Unknown)||(r!=ValueType::Integer&&r!=ValueType::Unknown))
                        diagnostics_.error("E3030","arithmetic operators require integer operands",e.span);
                    e.inferred_type=(l==ValueType::Integer&&r==ValueType::Integer)?ValueType::Integer:ValueType::Unknown;
                    return e.inferred_type;
                }
                case Expression::Kind::Negate: {
                    if(!e.left) return ValueType::Unknown;
                    const auto t=recurse(recurse,*e.left);
                    if(t!=ValueType::Integer&&t!=ValueType::Unknown) diagnostics_.error("E3031","unary '-' requires an integer operand",e.span);
                    e.inferred_type=t; return t;
                }
                case Expression::Kind::Equal:
                case Expression::Kind::Less:
                case Expression::Kind::Greater: {
                    if(!e.left||!e.right) return ValueType::Unknown;
                    const auto l=recurse(recurse,*e.left), r=recurse(recurse,*e.right);
                    if(l!=ValueType::Unknown && r!=ValueType::Unknown) {
                        const bool allowed=e.kind==Expression::Kind::Equal ? l==r : (l==ValueType::Integer && r==ValueType::Integer);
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
            if (s.kind == Statement::Kind::Import) {
                if(in_function) diagnostics_.error("E3025","module imports are only allowed at the top level",s.span);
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
            if(local_scopes.back().contains(parameter.name))
                diagnostics_.error("E3017","duplicate parameter '"+parameter.name+"'",parameter.span);
            else local_scopes.back().emplace(parameter.name,ValueType::Unknown);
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