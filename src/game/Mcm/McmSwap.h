#pragma once
// Internal to the core (never included by a module): the runtime module swap's view of the extension registries. None of this is exported.
#include <string>

namespace mcm_swap
{
    void SetExtensionModuleScope(char const* moduleKey);
    bool HasRejectedRuntimeExtension(char const* moduleKey);
    bool CanUnregisterModuleExtensions(char const* moduleKey, std::string& refusal);
    void UnregisterModuleExtensions(char const* moduleKey);
    void NoteLegacyModuleOverride(char const* moduleKey);

    struct ExtensionScopeGuard
    {
        explicit ExtensionScopeGuard(char const* moduleKey) { SetExtensionModuleScope(moduleKey); }
        ~ExtensionScopeGuard() { SetExtensionModuleScope(nullptr); }
        ExtensionScopeGuard(ExtensionScopeGuard const&) = delete;
        ExtensionScopeGuard& operator=(ExtensionScopeGuard const&) = delete;
    };
}
