#ifndef AUTH_H
#define AUTH_H

#include "model.h"
#include "error.h"
int authLogin(UserNode* userHead,
    UserNode** currentUser,
    const char* email,
    const char* password);
int authRegister(UserNode** userHead,
    UserNode** currentUser,
    const char* email,
    const char* name,
    const char* password);

#endif