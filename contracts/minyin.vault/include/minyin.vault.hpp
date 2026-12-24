#pragma once

#include <eosio/asset.hpp>
#include <eosio/eosio.hpp>
#include <eosio/time.hpp>

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "minyin.vault.db.hpp"

using namespace eosio;
using std::string;
using std::string_view;

namespace flon {

class [[eosio::contract("minyin.vault")]] minyin_vault : public contract {
public:
  using contract::contract;

  minyin_vault(eosio::name receiver, eosio::name code, datastream<const char*> ds)
  : contract(receiver, code, ds),
    _global(get_self(), get_self().value)
  {
    _gstate = _global.exists() ? _global.get() : global_t{};
  }

  ~minyin_vault() {
    if (_save_state) _global.set(_gstate, get_self());
  }

  ACTION init(const name& admin) ;

  ACTION setadmin(const name& admin);

  ACTION setpause(const bool& paused);

  ACTION addoptype(const name& submitter, const name& op_type, const string& desc, const asset& amount);
  ACTION editoptype(const name& submitter, const name& op_type, const string& desc, const asset& amount);
  ACTION deloptype(const name& submitter, const name& op_type);

  [[eosio::on_notify("cisum.token::transfer")]]
  void ontransfer(const name& from, const name& to, const asset& quantity, const string& memo);

private:
  global_singleton _global;
  global_t         _gstate;
  bool             _save_state = true;

  void require_admin() const;
  void require_optype_perm(const name& submitter) const;
  bool optype_exists(const name& op_type) const;
};

} // namespace flon
