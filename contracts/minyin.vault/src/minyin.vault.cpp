#include "minyin.vault.hpp"

#include <flon/consts.hpp>
#include <flon/flon.token.hpp>
#include <flon.auth/flon.auth.hpp>
#include "base/utils.hpp"

namespace flon {

using eosio::asset;
using eosio::check;
using eosio::is_account;
using eosio::name;
using std::string;

void minyin_vault::require_optype_perm(const name& submitter) const {
  require_auth(submitter);
  flonauth::checkrole_action checkrole(CISUMAUTH_CONTRACT, {get_self(), "active"_n});
  checkrole.send(get_self(), submitter, "paytypeManage");
}

bool minyin_vault::optype_exists(const name& op_type) const {
  optypes_idx types(get_self(), get_self().value);
  const auto bytype = types.get_index<"bytype"_n>();
  return bytype.find(op_type.value) != bytype.end();
}

static void validate_price(name op, const string& desc, const asset& amount) {
  CHECKC(op.value && op != "minyinvote"_n && op != "createsong"_n, err::INVALID_FORMAT, "invalid or reserved type");
  CHECKC(!desc.empty() && desc.size() <= 128, err::INVALID_FORMAT, "invalid description");
  CHECKC(amount.is_valid() && amount.amount > 0 && amount.symbol == CISUM_SYM, err::INVALID_FORMAT, "invalid CISUM amount");
}

void minyin_vault::editoptype(const name& submitter, const name& op_type, const string& desc, const asset& amount) {
  require_optype_perm(submitter);
  validate_price(op_type, desc, amount);
  optypes_idx types(get_self(), get_self().value);
  auto idx = types.get_index<"bytype"_n>();
  const auto itr = idx.find(op_type.value);
  CHECKC(itr != idx.end(), err::RECORD_NO_FOUND, "operation type not found");
  idx.modify(itr, same_payer, [&](auto& row) {
    row.desc = desc;
    row.amount.emplace(amount);
  });
}

void minyin_vault::addoptype(const name& submitter, const name& op_type, const string& desc, const asset& amount) {
  require_optype_perm(submitter);
  validate_price(op_type, desc, amount);
  CHECKC(!optype_exists(op_type), err::INVALID_FORMAT, "operation type already exists");
  optypes_idx types(get_self(), get_self().value);
  types.emplace(get_self(), [&](auto& row) {
    row.id = types.available_primary_key();
    row.op_type = op_type;
    row.desc = desc;
    row.amount.emplace(amount);
    row.created_at = current_time_point();
  });
}

void minyin_vault::deloptype(const name& submitter, const name& op_type) {
  require_optype_perm(submitter);
  optypes_idx types(get_self(), get_self().value);
  auto bytype = types.get_index<"bytype"_n>();
  const auto itr = bytype.find(op_type.value);
  CHECKC(itr != bytype.end(), err::RECORD_NO_FOUND, "operation type not found");
  bytype.erase(itr);
}

void minyin_vault::require_admin() const {
  CHECKC(_gstate.admin.value != 0, err::RECORD_NO_FOUND, "admin not set");
  CHECKC(has_auth(get_self()) || has_auth(_gstate.admin), err::DID_NOT_AUTH, "admin/contract only");
}

void minyin_vault::init(const name& admin) {
  require_auth(get_self());

  CHECKC(is_account(admin), err::ACCOUNT_INVALID, "admin not exist");
  _gstate.admin = admin;
  _gstate.paused = false;
}

void minyin_vault::setadmin(const name& admin) {
  require_auth(get_self());
  CHECKC(is_account(admin), err::ACCOUNT_INVALID, "admin not exist");
  _gstate.admin = admin;
}

void minyin_vault::setpause(const bool& paused) {
  require_admin();
  _gstate.paused = paused;
}

void minyin_vault::ontransfer(const name& from, const name& to, const asset& quantity, const string& memo) {
  if (from == get_self() || to != get_self()) return;

  CHECKC(!_gstate.paused, err::UNDER_MAINTENANCE, "contract paused");
  CHECKC(get_first_receiver() == CISUM_CONTRACT, err::INVALID_FORMAT, "invalid token contract");
  CHECKC(quantity.is_valid(), err::INVALID_FORMAT, "invalid quantity");
  CHECKC(quantity.amount > 0, err::NOT_POSITIVE, "must transfer positive");
  CHECKC(quantity.symbol == CISUM_SYM, err::SYMBOL_MISMATCH, "symbol mismatch");
  CHECKC(memo.size() <= 256, err::INVALID_FORMAT, "memo too long");

  // memo formats:
  // 1) minyinvote[....]
  auto parts = ::split(string_view(memo), ":");
  CHECKC(!parts.empty(), err::INVALID_FORMAT, "empty memo");

  const auto op = parts[0];

  if (op == "minyinvote") {
    return;
  }
  if (op == "createsong") {
    return;
  }

  optypes_idx types(get_self(), get_self().value);
  const auto idx = types.get_index<"bytype"_n>();
  const name key{op};
  const auto itr = idx.find(key.value);
  if (itr != idx.end()) {
    CHECKC(key.to_string() == op, err::INVALID_FORMAT, "invalid operation type");
    CHECKC(!itr->amount.has_value() || itr->amount.value() == quantity, err::INVALID_FORMAT, "incorrect payment amount");
    return;
  }
  CHECKC(false, err::INVALID_FORMAT, string("unknown memo op: ") + string(op));
}

} // namespace flon
