#pragma once

#include <Surelog/Design/FileContent.h>
#include <Surelog/ErrorReporting/ErrorContainer.h>
#include <Surelog/SourceCompile/SymbolTable.h>
#include <uhdm/vpi_user.h>

#include <span>

void CheckDuplicateAssignmentPatternKey(
    std::span<const SURELOG::FileContent* const> sourceFiles,
    const vpiHandle& uhdmDesign, SURELOG::ErrorContainer* errors,
    SURELOG::SymbolTable* symbols);
