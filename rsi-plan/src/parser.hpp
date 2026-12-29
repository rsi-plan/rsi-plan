#pragma once

#include "pddl_ast.hpp"
#include "lexer.hpp"

#include <string>

namespace autoplan {

DomainAST parse_domain_str(const std::string& content, const std::string& filename = "");
ProblemAST parse_problem_str(const std::string& content, const std::string& filename = "");

DomainAST parse_domain_file(const std::string& path);
ProblemAST parse_problem_file(const std::string& path);

void validate_semantics(const DomainAST& domain, const ProblemAST& problem);

} // namespace autoplan
