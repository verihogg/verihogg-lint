#pragma once

#include <Surelog/Design/Design.h>
#include <Surelog/ErrorReporting/ErrorContainer.h>
#include <Surelog/SourceCompile/SymbolTable.h>
#include <uhdm/vpi_user.h>

void CheckDuplicateAssignmentPatternKey(SURELOG::Design* design,
                                        const vpiHandle& uhdmDesign,
                                        SURELOG::ErrorContainer* errors,
                                        SURELOG::SymbolTable* symbols);
