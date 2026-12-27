// metaextra.ts:437 (manual override, rStats.js 1.50.0: PROGRESS.md V-7)
// The JS reads `level` of a metapropGlmm result as of a MetaResult: undefined there, and left out of the settings. The
// C++ union has no such alternative to read it from (metainf and metacum of metapropGlmm stopped with a TypeError).
js::Obj<::rs::_anon::pool_options> settingsOf(const std::variant<js::Obj<::rs::meta::metagen::MetaResult>, js::Obj<::rs::meta::metaother::MetapropGlmmResult>>& m, const js::Opt<js::Obj<::rs::meta::metagen::MetaCommonOptions>>& given__arg) {
  auto out = js::make<::rs::_anon::pool_options>();
  std::visit([&](const auto& r) {
    out->methodTau = r->methodTau;
    out->methodRandomCi = r->methodRandomCi;
    const js::Opt<js::String> asked = js::is_undefined(given__arg) ? js::Opt<js::String>() : js::cast<js::Opt<js::String>>((*given__arg)->methodTau);
    if (!asked || *asked == r->methodTau) out->methodTauCi = r->methodTauCi;
    if constexpr (requires { r->level; }) out->level = r->level;
    out->levelMa = r->levelMa;
    out->levelPredict = r->levelPredict;
    out->levelHetstat = r->levelHetstat;
    out->nullTE = r->nullTE;
  }, m);
  return out;
}
