// metaextra.ts:452 (manual override, rStats.js 1.50.0: PROGRESS.md V-7)
// The JS returns the metapropGlmm result as a MetaResult. Its Q has two values (Wald and likelihood ratio), which the
// number Q of the C++ struct cannot hold: the conversion threw inside the try, and every step was NaN. Only the fields
// that sequenceOf reads are copied (it is the only user of the steps).
js::Obj<::rs::meta::metagen::MetaResult> glmmStep(const js::Array<double>& event, const js::Array<double>& n, const js::Obj<::rs::_anon::MetaRefitInputs_options>& options) {
  js::Array<double> used = js::cast<js::Array<double>>(event.map([&](double _u, double i) -> double { return i; })).filter([&](double i) -> bool { return (!js::Number::isNaN(js::get(event, i)) && !js::Number::isNaN(js::get(n, i))); });
  auto none = [&](double k, double te, double se) -> js::Obj<::rs::meta::metagen::MetaResult> {
  double half = (js::cast<double>(::rs::distributions::normal::qnorm(js::arg_copy(js::cast<std::variant<double, js::Array<double>, js::Float64Array>>((0.5 + ((js::nullish<double>(js::deref(options, "levelMa")->levelMa, [&]() { return 0.95; })) / 2.0)))))) * se);
  js::Dict<js::Value> o = [&]() { js::Dict<js::Value> __o80; js::ref(__o80, "k") = js::cast<js::Value>(k); js::ref(__o80, "tau2") = js::cast<js::Value>(js::NaN); js::ref(__o80, "I2") = js::cast<js::Value>(js::NaN); return __o80; }();
  for (js::String p : js::arg_copy(js::Array<js::String>{js::String("common"), js::String("random")})) {
    js::Object_assign(o, [&]() { js::Dict<double> __o82; js::ref(__o82, js::concat(js::String("TE."), p)) = te; js::ref(__o82, js::concat(js::String("seTE."), p)) = se; js::ref(__o82, js::concat(js::String("lower."), p)) = (te - half); js::ref(__o82, js::concat(js::String("upper."), p)) = (te + half); js::ref(__o82, js::concat(js::String("pval."), p)) = js::NaN; return __o82; }());
  }
  return js::cast<js::Obj<::rs::meta::metagen::MetaResult>>(o);
};
  if ((js::length(used) == 1.0)) {
    double i = js::get(used, js::ii(0.0));
    js::Obj<::rs::models::glm::GlmFormulaResult> f = js::alt<js::Obj<::rs::models::glm::GlmFormulaResult>>(::rs::models::glm::glm(js::cast<std::variant<js::Array<double>, js::Array<std::variant<js::Array<double>, js::Float64Array>>, js::Float64Array, js::String>>(js::String("p ~ 1")), js::cast<std::variant<js::Array<double>, js::Array<js::Opt<std::variant<bool, double, js::String>>>, js::Array<std::variant<js::Array<double>, js::Float64Array>>, js::Dict<std::variant<js::Array<js::Opt<std::variant<bool, double, js::String>>>, js::Float64Array>>, js::Float64Array>>([&]() { js::Dict<std::variant<js::Array<js::Opt<std::variant<bool, double, js::String>>>, js::Float64Array>> __o84; js::ref(__o84, "p") = js::cast<std::variant<js::Array<js::Opt<std::variant<bool, double, js::String>>>, js::Float64Array>>(js::Array<double>{(js::get(event, i) / js::get(n, i))}); js::ref(__o84, "w") = js::cast<std::variant<js::Array<js::Opt<std::variant<bool, double, js::String>>>, js::Float64Array>>(js::Array<double>{js::get(n, i)}); return __o84; }()), js::cast<js::Opt<std::variant<js::Obj<::rs::models::glm::GlmFormulaOptions>, js::Obj<::rs::models::glm::GlmOptions>>>>([&]() { auto __o85 = js::make<::rs::models::glm::GlmFormulaOptions>(); __o85->family = js::cast<js::Opt<std::variant<js::Obj<::rs::models::glmFamily::GlmFamilySpec>, js::String>>>(js::String("binomial")); __o85->weights = js::cast<js::Opt<std::variant<js::Array<js::Opt<double>>, js::Float64Array, js::String>>>(js::String("w")); return __o85; }())));
    return js::fn_of(none, "none")(1.0, js::get(js::deref(f, "coefficients")->coefficients, js::ii(0.0)), js::Math::sqrt(js::get(js::get_row(js::deref(::rs::models::glm::glmSummary(js::cast<js::Obj<::rs::models::glm::GlmResult>>(f)), "covUnscaled")->covUnscaled, js::ii(0.0)), js::ii(0.0))));
  }
  try {
    js::Obj<::rs::meta::metaother::MetapropGlmmResult> fit = ::rs::meta::metaother::metapropGlmm(event, n, js::cast<js::Opt<js::Obj<::rs::_anon::metapropGlmm_options>>>(options));
    auto out = js::make<::rs::meta::metagen::MetaResult>();
    out->k = fit->k; out->tau2 = fit->tau2; out->I2 = fit->I2;
    out->TE_common = fit->TE_common; out->seTE_common = fit->seTE_common; out->lower_common = fit->lower_common;
    out->upper_common = fit->upper_common; out->pval_common = fit->pval_common;
    out->TE_random = fit->TE_random; out->seTE_random = fit->seTE_random; out->lower_random = fit->lower_random;
    out->upper_random = fit->upper_random; out->pval_random = fit->pval_random;
    return out;
  }
  catch (...) {
    js::Caught e = js::Caught::current();
    if (js::is_error(e, "RangeError")) {
      js::rethrow(e);
    }
    return js::fn_of(none, "none")(js::length(used), js::NaN, js::NaN);
  }
  return js::cast<js::Obj<::rs::meta::metagen::MetaResult>>(js::undefined);  // (the end of the function)
}
