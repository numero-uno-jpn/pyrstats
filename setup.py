# The rest is in pyproject.toml. The extension is built by tools/python/build.mjs beforehand and is taken as a file; it
# uses the stable ABI, so one wheel serves Python 3.11 and later.
from setuptools import Distribution, setup


class WithExtension(Distribution):
    def has_ext_modules(self):
        return True


setup(distclass=WithExtension, options={"bdist_wheel": {"py_limited_api": "cp311"}})
