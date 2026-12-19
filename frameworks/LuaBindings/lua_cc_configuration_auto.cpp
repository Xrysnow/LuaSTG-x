#include "lua_cc_configuration_auto.hpp"
#include "lua_conversion/lua_conversion.hpp"
#include "base/Configuration.h"

int lua_cc_Configuration_getValue(lua_State* lua_S)
{
	LUA_INVOKE_HEADER("cc.Configuration", "cc.Configuration:getValue");
	LUA_TRY_INVOKE_R(2, &cc::Configuration::getValue);
	LUA_TRY_INVOKE_R(1, ([](const cc::Configuration* obj,std::string_view arg0){{return obj->getValue(std::move(arg0));}}));
	LUA_INVOKE_FOOTER("1,2");
}
int lua_cc_Configuration_setValue(lua_State* lua_S)
{
	LUA_INVOKE_HEADER("cc.Configuration", "cc.Configuration:setValue");
	LUA_TRY_INVOKE_R(2, &cc::Configuration::setValue);
	LUA_INVOKE_FOOTER("2");
}
int lua_cc_Configuration_getInstance(lua_State* lua_S)
{
	LUA_SINVOKE_HEADER("cc.Configuration", "cc.Configuration:getInstance");
	LUA_TRY_INVOKE_R(0, &cc::Configuration::getInstance);
	LUA_SINVOKE_FOOTER("0");
}
int luaReg_cc_configuration_ccConfiguration(lua_State* lua_S)
{
	LUA_ENTRY("cc");
	LUA_CLS_DEF(cc::Configuration, "Configuration", "cc.Configuration",
		nullptr, nullptr);
	LUA_METHOD("getValue", lua_cc_Configuration_getValue);
	LUA_METHOD("setValue", lua_cc_Configuration_setValue);
	LUA_METHOD("getInstance", lua_cc_Configuration_getInstance);
	LUA_CLS_END();
	LUA_ENTRY_END(1);
	return 0;
}

int register_all_cc_configuration(lua_State* lua_S)
{
	luaReg_cc_configuration_ccConfiguration(lua_S);
	return 0;
}
