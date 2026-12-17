#ifndef SECRETS_LOADER_H
#define SECRETS_LOADER_H

#if __has_include("secrets.h")
  #include "secrets.h"
#else
  #include "secrets_template.h"
#endif

#endif // SECRETS_LOADER_H
