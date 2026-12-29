// Python names of the JS names. The same rule as rspy::snake (port/python/py_node.hpp): python/tests checks that they agree.
const up = (c) => c >= 'A' && c <= 'Z';
const low = (c) => c >= 'a' && c <= 'z';
const digit = (c) => c >= '0' && c <= '9';

export function snake(s) {
  let out = '';
  for (let i = 0; i < s.length; i++) {
    const c = s[i];
    if (up(c)) {
      if (i > 0) {
        const p = s[i - 1];
        const next = i + 2 < s.length && low(s[i + 1]) && low(s[i + 2]);
        if (low(p) || digit(p) || (up(p) && next)) out += '_';
      }
      out += c.toLowerCase();
    } else out += low(c) || digit(c) || c === '_' || c.charCodeAt(0) >= 0x80 ? c : '_';
  }
  return out;
}

const KEYWORDS = new Set(('False None True and as assert async await break class continue def del elif else except finally for from ' +
  'global if import in is lambda nonlocal not or pass raise return try while with yield').split(' '));
export const pyName = (s) => (KEYWORDS.has(snake(s)) ? `${snake(s)}_` : snake(s));

// Functions whose Python names would be the same as another's, and those that the rule splits in the wrong place
export const FUNCTION_NAMES = { Anova: 'car_anova', ICC: 'psych_icc', RNGkind: 'rng_kind', seSpPPVNPV: 'se_sp_ppv_npv' };
// (R's self-starting models: SSlogis -> ss_logis)
// A module of functions by subject takes another name where there is a function of its name: importing pyrstats.format
// would put the module in the place of pyrstats.format(). (r-code is no name in Python, r_code a function)
const MODULE_NAMES = { emmeans: 'marginal_means', format: 'formatting', 'r-code': 'rcode' };
export const moduleName = (entry) => MODULE_NAMES[entry] ?? entry;

export const functionName = (s) => FUNCTION_NAMES[s] ?? (/^SS[a-z]/.test(s) ? `ss_${pyName(s.slice(2))}` : pyName(s));
