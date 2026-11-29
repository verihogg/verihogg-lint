#pragma once

#include <Surelog/Design/FileContent.h>
#include <Surelog/ErrorReporting/ErrorContainer.h>
#include <Surelog/SourceCompile/SymbolTable.h>

#include <span>

void CheckDuplicateAssignmentPatternKey(
    std::span<const SURELOG::FileContent* const> sourceFiles,
    SURELOG::ErrorContainer* errors, SURELOG::SymbolTable* symbols);
