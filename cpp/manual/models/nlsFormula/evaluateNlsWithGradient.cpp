// nlsFormula.ts:267 (manual override, ユーザー承認 2026-12-13: PROGRESS.md の B-20)
// As the generated one, but the symbolic derivatives of the last expression are kept: the TS builds them again for
// every row (`parameterNames.map(name => evaluateNlsExpression(differentiateNls(expr, name), ...))`), and the C++ paid
// for each tree's nodes (allocation, std::string fields, the recursive destruction): half of nlsConfint's time.
// differentiateNls is pure and no code writes the nodes of an expression (nlsFormula.ts, nls.ts), so a kept tree is
// the one it would build. The key holds the expression itself (its nodes stay alive: no address is reused).
js::Obj<::rs::_anon::evaluateNlsWithGradient_Result> evaluateNlsWithGradient(const std::variant<js::Obj<::rs::_anon::ParsedNlsFormula_responseExpression2>, js::Obj<::rs::_anon::ParsedNlsFormula_responseExpression3>, js::Obj<::rs::_anon::ParsedNlsFormula_responseExpression4>, js::Obj<::rs::_anon::ParsedNlsFormula_responseExpression5>, js::Obj<::rs::_anon::ParsedNlsFormula_responseExpression>>& expr, const js::Dict<double>& data, const js::Dict<double>& parameters, const js::Array<js::String>& parameterNames) {
  using Expr = std::decay_t<decltype(expr)>;
  static Expr cachedExpr;
  static std::vector<std::pair<js::String, Expr>> derivatives;
  const auto node = [](const Expr& e) { return std::visit([](const auto& o) -> const void* { return o.get(); }, e); };
  if (cachedExpr.index() != expr.index() || node(cachedExpr) != node(expr)) {
    cachedExpr = expr;
    derivatives.clear();
  }
  const auto derivative = [&](const js::String& name) -> const Expr& {
    for (const auto& d : derivatives)
      if (d.first == name) return d.second;
    derivatives.emplace_back(name, ::rs::models::nlsFormula::differentiateNls(expr, name));
    return derivatives.back().second;
  };
  double value = ::rs::models::nlsFormula::evaluateNlsExpression(expr, data, parameters);  // nlsFormula.ts:273
  js::Array<double> gradient = js::cast<js::Array<double>>(parameterNames.map([&](js::String name) -> double { return ::rs::models::nlsFormula::evaluateNlsExpression(derivative(name), data, parameters); }));  // nlsFormula.ts:274
  return [&]() { auto __o63 = js::make<::rs::_anon::evaluateNlsWithGradient_Result>(); __o63->value = value; __o63->gradient = gradient; return __o63; }();  // nlsFormula.ts:275
}
