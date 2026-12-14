// MCM: the ABI layer of the core (MCM API 1.x). McmAbiLayout() prints sizeof of the module-facing classes at boot;
// McmApiVersion()/McmHasCapability() are what a module may ask at run time.
#ifndef MANGOS_MCM_ABI_H
#define MANGOS_MCM_ABI_H

// one line: "MCM ABI ScriptInfo=<size> Map=<size> ..."
char const* McmAbiLayout();

// McmApiVersion() = major << 16 | minor. McmHasCapability("hook.<name>") is true when this core has the hook
// (McmCapabilities.inc). A module that cannot run without a capability lists it in mcm_caps.txt and the loader refuses it.
unsigned int McmApiVersion();
bool McmHasCapability(char const* name);

#endif
