#pragma once

namespace SURELOG {
class Design;
class ErrorContainer;
class SymbolTable;
}  // namespace SURELOG

void CheckLegalFileExtensions(SURELOG::Design* design,
                              SURELOG::ErrorContainer* errors,
                              SURELOG::SymbolTable* symbols);
