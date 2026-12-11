#pragma once

#include <Surelog/Design/Design.h>
#include <Surelog/ErrorReporting/ErrorContainer.h>
#include <Surelog/SourceCompile/SymbolTable.h>

void CheckLongIfElseIf(const SURELOG::FileContent* fileContent,
                       SURELOG::ErrorContainer* errors,
                       SURELOG::SymbolTable* symbols);
