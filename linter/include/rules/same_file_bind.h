#pragma once

namespace SURELOG {
class Design;
class ErrorContainer;
class SymbolTable;
}  // namespace SURELOG

void CheckSameFileBind(SURELOG::Design* design, SURELOG::ErrorContainer* errors,
                       SURELOG::SymbolTable* symbols);
