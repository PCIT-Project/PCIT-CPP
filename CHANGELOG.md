# Change Log

<!---------------------------------->
<a name="v0.0.458.3"></a>
## v0.0.458.3

### Panther
- Fixed incorrect error of circular dependency when a struct implements the 2 or more interfaces that each have at least 1 member
- Fixed `@_implementsInterface()` for array and array reference types when the interface is a builtin iterable interface


<!---------------------------------->
<a name="v0.0.458.2"></a>
## v0.0.458.2

### Panther
- Fixed race condition in semantic analysis of interface impl with 1 or more members


<!---------------------------------->
<a name="v0.0.458.1"></a>
## v0.0.458.1

### Panther
- Fixed stalling in some cases where a `when` coditional or `when` `switch` is a child of a `when` conditional or `when` `switch` that's a child of a type


<!---------------------------------->
<a name="v0.0.458.0"></a>
## v0.0.458.0

### Panther
- Changed interface impl members to take the existing implementation of that interface - specialization is no longer permitted
	- This is because it is ambiguous which implementation an implementation map (such as `impl(T:IInterface)`) should take

### Misc
- Updated to [Panther-std v0.0.91.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.91.0)


<!---------------------------------->
<a name="v0.0.457.0"></a>
## v0.0.457.0

### Misc
- Updated to [Panther-std v0.0.90.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.90.0)


<!---------------------------------->
<a name="v0.0.456.7"></a>
## v0.0.456.7

### Panther
- Fixed type of interface impl member accessor when done through an interface pointer map


<!---------------------------------->
<a name="v0.0.456.6"></a>
## v0.0.456.6

### Panther
- Fixed function resolution when a type legally implements an interface multiple times (at least one of the implementations is a member)
- Fixed incorrectly emitting a fatal diagnostic when an interface impl with a member is passed by a `when`


<!---------------------------------->
<a name="v0.0.456.5"></a>
## v0.0.456.5

### Panther
- Fixed race condition of checking if an interface impl for that interface and type was already defined


<!---------------------------------->
<a name="v0.0.456.4"></a>
## v0.0.456.4

### Panther
- Fixed lowering of interface member impls that have 0 methods or members


<!---------------------------------->
<a name="v0.0.456.3"></a>
## v0.0.456.3

### Panther
- Fixed semantic analysis of interface impl method when the parent impl is defined in `when`


<!---------------------------------->
<a name="v0.0.456.2"></a>
## v0.0.456.2

### Panther
- Fixed lowering of member methods that have inline vtables


<!---------------------------------->
<a name="v0.0.456.1"></a>
## v0.0.456.1

### Panther
- Fixed emitting error diagnostic that a templated type needs to be instantiated when it's an alias template


<!---------------------------------->
<a name="v0.0.456.0"></a>
## v0.0.456.0

### Panther
- Added interface members
	- (Instead of a method in an interface, you can put another interface (or mix and match))


<!---------------------------------->
<a name="v0.0.455.1"></a>
## v0.0.455.1

### Panther
- Fixed alias of alias template


<!---------------------------------->
<a name="v0.0.455.0"></a>
## v0.0.455.0

### Panther
- Added `@options.debugContainer` to standard library when importing in the build mode or scripting mode


<!---------------------------------->
<a name="v0.0.454.0"></a>
## v0.0.454.0

### Panther
- Changed Array Reference `.data()` to be non-optional

### Misc
- Updated to [Panther-std v0.0.89.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.89.0)


<!---------------------------------->
<a name="v0.0.453.0"></a>
## v0.0.453.0

### Panther
- Added optional unwrap conditionals


<!---------------------------------->
<a name="v0.0.452.0"></a>
## v0.0.452.0

### Panther
- Removed for loop indexing
	- Use `std.ranageFor()` / `std.reverseRanageFor()` or manual creation of variable with a `defer` to increment / decrement

### Misc
- Updated to [Panther-std v0.0.88.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.88.0)


<!---------------------------------->
<a name="v0.0.451.0"></a>
## v0.0.451.0

### Panther
- Added template aliases

### Misc
- Updated to [Panther-std v0.0.87.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.87.0)


<!---------------------------------->
<a name="v0.0.450.0"></a>
## v0.0.450.0

### Misc
- Updated to [Panther-std v0.0.86.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.86.0)
	- includes [Panther-std v0.0.85.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.85.0)


<!---------------------------------->
<a name="v0.0.449.0"></a>
## v0.0.449.0

### Panther
- Added `pantherVMNumCPUs`


<!---------------------------------->
<a name="v0.0.448.4"></a>
## v0.0.448.4

### Panther
- Fixed default operator `copy` and `move` not being created if a member's respective operator `copy` or `move` errors
- Fixed semantic analysis of `while` `true` loops that are function terminated


<!---------------------------------->
<a name="v0.0.448.3"></a>
## v0.0.448.3

### Panther
- Fixed lowering of `try`/`catch` expression of a polymorphic interface call where the interterface only has 1 method
- Fixed lowering of `try`/`else` expression of a polymorphic interface call


<!---------------------------------->
<a name="v0.0.448.2"></a>
## v0.0.448.2

### Panther
- Fixed `pantherVMMemPageDealloc` incorrectly erroring that a page was already deallocated when it was re-allocated
- Fixed missing location info for error of checked arithmetic


<!---------------------------------->
<a name="v0.0.448.1"></a>
## v0.0.448.1

### Panther
- Fixed name resolution when inside a function that has attribute `#nonTemplateDependent` and is inside a templated struct, and an identifier that's defined within the function (or a parameter) has a same name as a member of that struct


<!---------------------------------->
<a name="v0.0.448.0"></a>
## v0.0.448.0

### Misc
- Updated to [Panther-std v0.0.84.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.84.0)


<!---------------------------------->
<a name="v0.0.447.0"></a>
## v0.0.447.0

### Panther
- Added safe `move` of except parameters
- Fixed members of `this` in operator `move` being incorrectly requiring unsafe when assignment move


<!---------------------------------->
<a name="v0.0.446.5"></a>
## v0.0.446.5

### Panther
- Fixed checking that a constructor output is properly initialized when members are initialized is sub-scopes


<!---------------------------------->
<a name="v0.0.446.4"></a>
## v0.0.446.4

### Panther
- Fixed race condition in semantic analysis


<!---------------------------------->
<a name="v0.0.446.3"></a>
## v0.0.446.3

### Panther
- Fixed check that LHS of `== null` is optional or `RawPtr`


<!---------------------------------->
<a name="v0.0.446.2"></a>
## v0.0.446.2

### Panther
- Fixed missing check that a definition of `@panic` existence when `@_ctAlloc` is used and unreachable mode is panic


<!---------------------------------->
<a name="v0.0.446.1"></a>
## v0.0.446.1

### Panther
- Added missing check that all or no members of a constructor output value are initialized on `error`
- Fixed missing check for calls to a non-runtime special members in a runtime function
- Fixed lowering of `delete` on return parameters on `error` and error return parameters on `return` even when it's not initialized
- Fixed missing checks for validity of needed `delete` calls on return parameters on `error` and error return parameters on `return`
- Fixed missing checks on automatic call to `delete` on local variables
	- Also fixes race condition when in a comptime function call
- Fixed missing checks on call to `delete` on created iterator for `for`
	- Also fixes race condition when in a comptime function call


<!---------------------------------->
<a name="v0.0.446.0"></a>
## v0.0.446.0

### Panther
- Renamed "Value State" to "Lifetime State"
- Added requirement that the all values in a defer block must have the same lifetime state when at declaration and execution


<!---------------------------------->
<a name="v0.0.445.1"></a>
## v0.0.445.1

### Panther
- Fixed race condition in semantic analysis when comptime calling of assignment that requires a call to `delete` but the initialization is trivial
- Fixed missing check that a function statement cannot be a auto-comptime call


<!---------------------------------->
<a name="v0.0.445.0"></a>
## v0.0.445.0

### Panther
- Added checking that `mut` parameters are initialized on function termination
- Added safe `move`  of `mut` parameters
- Added ability to initialize a value that was moved-from


<!---------------------------------->
<a name="v0.0.444.1"></a>
## v0.0.444.1

### Panther
- Fixed lowering of some assignments not calling `delete` when necessary
- Fixed missing source location info for some calls to `delete`


<!---------------------------------->
<a name="v0.0.444.0"></a>
## v0.0.444.0

### Misc
- Updated to [Panther-std v0.0.83.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.83.0)


<!---------------------------------->
<a name="v0.0.443.0"></a>
## v0.0.443.0

### Panther
- Added `when` conditional and `when` `switch` within an interface definition


<!---------------------------------->
<a name="v0.0.442.2"></a>
## v0.0.442.2

### Panther
- Fixed missing check that a parameter is accessible in that scope


<!---------------------------------->
<a name="v0.0.442.1"></a>
## v0.0.442.1

### Panther
- Fixed race condition when using interface `impl`s
- Fixed deducer `impls` instantiations that are defined within the interface
- Fixed comptime address of global variable


<!---------------------------------->
<a name="v0.0.442.0"></a>
## v0.0.442.0

### Panther
- Added attribute `#nonTemplateDependent` to `when` conditionals and `when` `switch`
- Added symbols with `#nonTemplateDepended` being accessible without the parent struct accessor within the same scope as it was declared
- Fixed `when` `switch` with `Bool` and `Bool32`


<!---------------------------------->
<a name="v0.0.441.3"></a>
## v0.0.441.3

### Panther
- Fixed checking for missing `case`s and unneeded `else` in `when` `switch`


<!---------------------------------->
<a name="v0.0.441.2"></a>
## v0.0.441.2

### Panther
- Fixed race condition when depending on a symbol in a `when` conditional or `when` switch
- Fixed lowering of union accessor checking


<!---------------------------------->
<a name="v0.0.441.1"></a>
## v0.0.441.1

### Panther
- Fixed `@_implementsInterface()` checking when using aliases


<!---------------------------------->
<a name="v0.0.441.0"></a>
## v0.0.441.0

### Panther
- Added `@_implementsInterface()`

### Misc
- Updated to [Panther-std v0.0.82.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.82.0)


<!---------------------------------->
<a name="v0.0.440.0"></a>
## v0.0.440.0

### Panther
- Added `@completeInit()`

### Misc
- Updated to [Panther-std v0.0.81.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.81.0)


<!---------------------------------->
<a name="v0.0.439.1"></a>
## v0.0.439.1

### Panther
- Fixed incorrect self-dependency checking (such as recursive functions)


<!---------------------------------->
<a name="v0.0.439.0"></a>
## v0.0.439.0

### Misc
- Updated to [Panther-std v0.0.80.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.80.0)


<!---------------------------------->
<a name="v0.0.438.1"></a>
## v0.0.438.1

### Panther
- Fixed `@_numBits<{F80, true}>()` giving the value 80 (correct is 128)


<!---------------------------------->
<a name="v0.0.438.0"></a>
## v0.0.438.0

### Panther
- Added support for `F128` on x86_64
- Fixed comptime `@_zext`, `@_sext`, `@_fext`, `@_trunc`, `@_ftrunc` in some cases
	- Also fixes comptime operator `as` that lowers to these intrinsics
- Fixed `when` `switch` in a non-local scope that has attribute `#partial` and the condition value doesn't match any cases


<!---------------------------------->
<a name="v0.0.437.3"></a>
## v0.0.437.3

### PCIT_core
- Fixed rounding mode of float operations


<!---------------------------------->
<a name="v0.0.437.2"></a>
## v0.0.437.2

### Panther
- Fixed compiler fatal when parsing a floating-point literal with a `+` as the exponent sign
- Fixed checking for too large floating-point literals


<!---------------------------------->
<a name="v0.0.437.1"></a>
## v0.0.437.1

### Panther
- Fixed terminated checking for `while` loops that has a comptime `true` as the condition and do not contain any `break` statements
- Fixed terminated checking for `while` loops that don't have comptime `true` as the condition and have a body that's function terminated
- Fixed `while` loops that has a comptime `false` as the condition being considered as `true` for termination checking and lowering


<!---------------------------------->
<a name="v0.0.437.0"></a>
## v0.0.437.0

### Panther
- Added global variable attribute `#export`


<!---------------------------------->
<a name="v0.0.436.0"></a>
## v0.0.436.0

### Panther
- Added `unsafe` expressions

### Misc
- Updated to [Panther-std v0.0.79.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.79.0)


<!---------------------------------->
<a name="v0.0.435.0"></a>
## v0.0.435.0

### Misc
- Updated to [Panther-std v0.0.78.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.78.0)


<!---------------------------------->
<a name="v0.0.434.1"></a>
## v0.0.434.1

### Panther
- Fixed value state determination on backwards loop terminator being incorrectly affected by subscopes of the same level


<!---------------------------------->
<a name="v0.0.434.0"></a>
## v0.0.434.0

### Panther
- Added `@_getUnderlyingTypeID`


<!---------------------------------->
<a name="v0.0.433.5"></a>
## v0.0.433.5

### Panther
- Fixed semantic analysis of array references that have a deducer terminator


<!---------------------------------->
<a name="v0.0.433.4"></a>
## v0.0.433.4

### Panther
- Fixed lowering of `&&` and `||` with expressions that create control flow


<!---------------------------------->
<a name="v0.0.433.3"></a>
## v0.0.433.3

### Panther
- Fixed missing checks for `try` function calls for discarded return values or returning `Void` as an expression


<!---------------------------------->
<a name="v0.0.433.2"></a>
## v0.0.433.2

### Panther
- Fixed missing check that LHS of method call is initialized


<!---------------------------------->
<a name="v0.0.433.1"></a>
## v0.0.433.1

### Panther
- Fixed stalling during semantic analysis when `when` statement has a child symbol that has a child symbol


<!---------------------------------->
<a name="v0.0.433.0"></a>
## v0.0.433.0

### Panther
- Added `@_numOffsetBytes`


<!---------------------------------->
<a name="v0.0.432.6"></a>
## v0.0.432.6

### Panther
- Fixed determining value state when the change occurs within a subscope over multiple subscopes
- Fixed missing check for undetermined value state on backwards loop


<!---------------------------------->
<a name="v0.0.432.5"></a>
## v0.0.432.5

### Panther
- Fixed checking for number of `case` statements in a `switch` statements where there are >= 2^64 possible values (such as a `UI64`)


<!---------------------------------->
<a name="v0.0.432.4"></a>
## v0.0.432.4

### Panther
- Fixed lowering of `while` loops that has a comptime `true` as the condition and that are function terminated
- Fixed terminated checking for `while` loops that has a comptime `true` as the condition


<!---------------------------------->
<a name="v0.0.432.3"></a>
## v0.0.432.3

### Panther
- Fixed lowering of two or more functions that have the same type and have named error returns when adding debug info


<!---------------------------------->
<a name="v0.0.432.2"></a>
## v0.0.432.2

### Panther
- Fixed semantic analysis of type accessors for non-structs when the LHS has no member with the name of the RHS


<!---------------------------------->
<a name="v0.0.432.1"></a>
## v0.0.432.1

### Panther
- Fixed lowering of erroring function calls where error values are discarded


<!---------------------------------->
<a name="v0.0.432.0"></a>
## v0.0.432.0

### Panther
- Added deleted types

### Misc
- Updated to [Panther-std v0.0.77.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.77.0)


<!---------------------------------->
<a name="v0.0.431.0"></a>
## v0.0.431.0

### Panther
- Added array reference `.subarray()`


<!---------------------------------->
<a name="v0.0.430.0"></a>
## v0.0.430.0

### Panther
- Added array `.isEmpty()`
- Added array reference `.isEmpty()`


<!---------------------------------->
<a name="v0.0.429.0"></a>
## v0.0.429.0

### Panther
- Added array `.first()` and `.last()`
- Added array reference `.first()` and `.last()`


<!---------------------------------->
<a name="v0.0.428.3"></a>
## v0.0.428.3

### Panther
- Fixed comptime indexing of arrays, pointer to arrays, and array references


<!---------------------------------->
<a name="v0.0.428.2"></a>
## v0.0.428.2

### Panther
- Fixed missing check for `#private` on operator `new`


<!---------------------------------->
<a name="v0.0.428.1"></a>
## v0.0.428.1

### Misc
- Updated to [Panther-std v0.0.76.1](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.76.1)


<!---------------------------------->
<a name="v0.0.428.0"></a>
## v0.0.428.0

### Panther
- Added operator `++` (array concatenation)

### Misc
- Updated to [Panther-std v0.0.76.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.76.0)


<!---------------------------------->
<a name="v0.0.427.0"></a>
## v0.0.427.0

### Misc
- Updated to [Panther-std v0.0.75.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.75.0)


<!---------------------------------->
<a name="v0.0.426.1"></a>
## v0.0.426.1

### Panther
- Fixed iteration of arrays / array references with terminators


<!---------------------------------->
<a name="v0.0.426.0"></a>
## v0.0.426.0

### Misc
- Updated to [Panther-std v0.0.74.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.74.0)


<!---------------------------------->
<a name="v0.0.425.3"></a>
## v0.0.425.3

### Panther
- Fixed incorrectly lowering wrapping checks modular arithmetic operators


<!---------------------------------->
<a name="v0.0.425.2"></a>
## v0.0.425.2

### Panther
- Fixed race condition in semantic analysis of symbols defined within methods of a template


<!---------------------------------->
<a name="v0.0.425.1"></a>
## v0.0.425.1

### Panther
- Fixed comptime operator `as` to array reference
- Fixed passing a string to a comptime function that returns a pointer to that string
- Fixed auto comptime calling of explicit operator `new`


<!---------------------------------->
<a name="v0.0.425.0"></a>
## v0.0.425.0

### Misc
- Updated to [Panther-std v0.0.73.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.73.0)


<!---------------------------------->
<a name="v0.0.424.1"></a>
## v0.0.424.1

### Panther
- Fixed race condition in semantic analysis of assignment `move`
- Fixed emitting error diagnostic for implicit conversion to a struct failing to select a template overload of operator `new`


<!---------------------------------->
<a name="v0.0.424.0"></a>
## v0.0.424.0

### Panther
- Changed attribute `#unsafe` to no longer make the entire function scope unsafe

### Misc
- Updated to [Panther-std v0.0.72.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.72.0)


<!---------------------------------->
<a name="v0.0.423.0"></a>
## v0.0.423.0

### Panther
- Added `@pthr.Warning`
- Added `@enableWarning`
- Added `@disableWarning`

### Misc
- Updated to [Panther-std v0.0.71.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.71.0)


<!---------------------------------->
<a name="v0.0.422.1"></a>
## v0.0.422.1

### Panther
- Fixed checking of unsafe assignment for some LHSs


<!---------------------------------->
<a name="v0.0.422.0"></a>
## v0.0.422.0

### Panther
- Added checking for unneeded/unused attributes of deleted overloads
- Removed returns from deleted overloads

### Misc
- Updated to [Panther-std v0.0.70.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.70.0)


<!---------------------------------->
<a name="v0.0.421.1"></a>
## v0.0.421.1

### Panther
- Fixed mutability check of accessors of a pointer to a struct

### Misc
- Updated to [Panther-std v0.0.69.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.69.0)


<!---------------------------------->
<a name="v0.0.421.0"></a>
## v0.0.421.0

### Misc
- Updated to [Panther-std v0.0.68.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.68.0)


<!---------------------------------->
<a name="v0.0.420.1"></a>
## v0.0.420.1

### Panther
- Fixed lowering of defers and automatic operator `delete`s on return within a function that errors and returns a value
	- They were being added twice


<!---------------------------------->
<a name="v0.0.420.0"></a>
## v0.0.420.0

### Panther
- Added support for operator `copy` with a `mut` `this`


<!---------------------------------->
<a name="v0.0.419.2"></a>
## v0.0.419.2

### Panther
- Fixed missing check for declaring a member variable with a deducer type with no default value


<!---------------------------------->
<a name="v0.0.419.1"></a>
## v0.0.419.1

### Panther
- Fixed moving variables that have attribute `#movable` when moved via assignment move


<!---------------------------------->
<a name="v0.0.419.0"></a>
## v0.0.419.0

### Misc
- Updated to [Panther-std v0.0.67.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.67.0)


<!---------------------------------->
<a name="v0.0.418.2"></a>
## v0.0.418.2

### Panther
- Fixed semantic analysis of templated children of templates
- Fixed semantic analysis of inline defined interface impl methods where the interface impl is that of a struct template


<!---------------------------------->
<a name="v0.0.418.1"></a>
## v0.0.418.1

### Panther
- Fixed `try`/`else` interface call expression that has an error return of `Void`


<!---------------------------------->
<a name="v0.0.418.0"></a>
## v0.0.418.0

### Panther
- Added attribute `#nonTemplateDependent`
- Fixed semantic analysis of expression `This`


<!---------------------------------->
<a name="v0.0.417.0"></a>
## v0.0.417.0

### Misc
- Updated to [Panther-std v0.0.66.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.66.0)


<!---------------------------------->
<a name="v0.0.416.0"></a>
## v0.0.416.0

### Panther
- Added operator `orElse`


<!---------------------------------->
<a name="v0.0.415.0"></a>
## v0.0.415.0

### Panther
- Added templated interface methods if `#nonPolymorphic`
- Fixed lowering default new of character in string


<!---------------------------------->
<a name="v0.0.414.0"></a>
## v0.0.414.0

### Panther
- Added comptime execution of comptime functions in runtime contexts


<!---------------------------------->
<a name="v0.0.413.0"></a>
## v0.0.413.0

### Panther
- Removed `@build.PantherBuildConfig.autoComptime`
	- Behavior is now equivalent to it being `true`


<!---------------------------------->
<a name="v0.0.412.4"></a>
## v0.0.412.4

### Panther
- Fixed variables with attribute `#global` with values that require comptime evaluation being considered as non-comptime values


<!---------------------------------->
<a name="v0.0.412.3"></a>
## v0.0.412.3

### Panther
- Fixed type accessor of builtin structs 


<!---------------------------------->
<a name="v0.0.412.2"></a>
## v0.0.412.2

### Panther
- Fixed missing check for comptime and runtime of implicit initialization operator `new`


<!---------------------------------->
<a name="v0.0.412.1"></a>
## v0.0.412.1

### Panther
- Fixed missing check for comptime and runtime of assignment operator `new` and implicit operator `new`


<!---------------------------------->
<a name="v0.0.412.0"></a>
## v0.0.412.0

### Panther
- Added operator `as` from interface pointer map to polymorphic interface reference


<!---------------------------------->
<a name="v0.0.411.1"></a>
## v0.0.411.1

### Panther
- Fixed missing check for operator `as` to an interface


<!---------------------------------->
<a name="v0.0.411.0"></a>
## v0.0.411.0

### Misc
- Updated to [Panther-std v0.0.65.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.65.0)


<!---------------------------------->
<a name="v0.0.410.4"></a>
## v0.0.410.4

### Panther
- Fixed semantic analysis of `else if` creating incorrect control flow in some cases
- Fixed some cases of value state tracking


<!---------------------------------->
<a name="v0.0.410.3"></a>
## v0.0.410.3

### PIR
- Fixed `ExecutionEngine`  incorrectly checking for wrapping of `@shr` and `@shl`


<!---------------------------------->
<a name="v0.0.410.2"></a>
## v0.0.410.2

### Panther
- Fixed comptime calling of compiler-generated special operators


<!---------------------------------->
<a name="v0.0.410.1"></a>
## v0.0.410.1

### Panther
- Fixed returning default-initialized manual-lifetime non-optional pointer from comptime


<!---------------------------------->
<a name="v0.0.410.0"></a>
## v0.0.410.0

### Panther
- Added better error diagnostics for why a function doesn't match an interface method
- Fixed automatic removal of `mut` pointer qualifiers for some cases


<!---------------------------------->
<a name="v0.0.409.0"></a>
## v0.0.409.0

### Panther
- Added automatic removal of a `mut` pointer qualifier if it is invalid for it to be `mut` (such as `Int*mut*`)
- Fixed semantic analysis of deducer matching checking for mismatching number of qualifiers


<!---------------------------------->
<a name="v0.0.408.0"></a>
## v0.0.408.0

### Panther
- Added attribute `#movable`


<!---------------------------------->
<a name="v0.0.407.0"></a>
## v0.0.407.0

### pthr
- Added action `download-libc`

### Misc
- Removed libc
	- Moved to [https://github.com/PCIT-Project/libc](https://github.com/PCIT-Project/libc)


<!---------------------------------->
<a name="v0.0.406.0"></a>
## v0.0.406.0

### Panther
- Renamed attribute `#priv` to `#private`
- Fixed crashing when a function requires an implementation for `@panic` and the implementation errored in semantic analysis

### Misc
- Updated to [Panther-std v0.0.64.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.64.0)


<!---------------------------------->
<a name="v0.0.405.0"></a>
## v0.0.405.0

### Misc
- Updated to [Panther-std v0.0.63.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.63.0)


<!---------------------------------->
<a name="v0.0.404.2"></a>
## v0.0.404.2

### Panther
- Fixed passing `null` to a labelled return improperly being considered as non-ephemeral


<!---------------------------------->
<a name="v0.0.404.1"></a>
## v0.0.404.1

### Panther
- Fixed lowering of circular dependencies of metadata such as `type Foo = struct { var foo: Foo*; }`


<!---------------------------------->
<a name="v0.0.404.0"></a>
## v0.0.404.0

### Misc
- Updated to [Panther-std v0.0.62.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.62.0)


<!---------------------------------->
<a name="v0.0.403.14"></a>
## v0.0.403.14

### Panther
- Fixed lowering of `try`/`else` polymorphic interface call


<!---------------------------------->
<a name="v0.0.403.13"></a>
## v0.0.403.13

### Panther
- Fixed lowering calls to interface methods in `try/else` with a non-named error value


<!---------------------------------->
<a name="v0.0.403.12"></a>
## v0.0.403.12

### Panther
- Fixed math infix of distinct alias of integral


<!---------------------------------->
<a name="v0.0.403.11"></a>
## v0.0.403.11

### Panther
- Fixed calling enum methods


<!---------------------------------->
<a name="v0.0.403.10"></a>
## v0.0.403.10

### Panther
- Fixed missing check for enumerator as LHS of accessor


<!---------------------------------->
<a name="v0.0.403.9"></a>
## v0.0.403.9

### Panther
- Fixed race condition in name resolution of types
- Fixed semantic analysis of usage of local variables with attribute `#global`


<!---------------------------------->
<a name="v0.0.403.8"></a>
## v0.0.403.8

### Panther
- Fixed lowering of optional of alias to `RawPtr`


<!---------------------------------->
<a name="v0.0.403.7"></a>
## v0.0.403.7

### Panther
- Fixed parser incorrectly emitting an unexpected end of file error diagnostic if a variable is the final symbol of the file
- Fixed incorrectly erroring that variables defined with `null` need to be explicitly typed even if they were
- Fixed operator `as` of `null`


<!---------------------------------->
<a name="v0.0.403.6"></a>
## v0.0.403.6

### Panther
- Fixed type checking of some term value categories


<!---------------------------------->
<a name="v0.0.403.5"></a>
## v0.0.403.5

### Panther
- Fixed missing check for too few cases in a `switch` 


<!---------------------------------->
<a name="v0.0.403.4"></a>
## v0.0.403.4

### Panther
- Fixed calling functions outside a function


<!---------------------------------->
<a name="v0.0.403.3"></a>
## v0.0.403.3

### Panther
- Fixed checking of some function calls for attributes `#rt` and `#ct`


<!---------------------------------->
<a name="v0.0.403.2"></a>
## v0.0.403.2

### Panther
- Fixed executing `@_ctAlloc` on Windows
- Fixed executing `@makeComptimeBuffer` for elements of size > 1


<!---------------------------------->
<a name="v0.0.403.1"></a>
## v0.0.403.1

### Panther
- Fixed type checking when using a builtin type method as an expression


<!---------------------------------->
<a name="v0.0.403.0"></a>
## v0.0.403.0

### Panther
- Added enumerators in scope when setting the value of subsequent enumerators


<!---------------------------------->
<a name="v0.0.402.0"></a>
## v0.0.402.0

### Panther
- Changed internal intrinsics to begin with `_`

### Misc
- Updated to [Panther-std v0.0.61.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.61.0)


<!---------------------------------->
<a name="v0.0.401.0"></a>
## v0.0.401.0

### pthr
- Improved estimation of real times in timings table


<!---------------------------------->
<a name="v0.0.400.1"></a>
## v0.0.400.1

### Panther
- Fixed error diagnostic for templated type expression arguments


<!---------------------------------->
<a name="v0.0.400.0"></a>
## v0.0.400.0

### pthr
- Added console argument option `-noInterpreterDebugger`


<!---------------------------------->
<a name="v0.0.399.3"></a>
## v0.0.399.3

### Panther
- Fixed operator `delete` of iterators not being called when a `return` or `error` occurs in the main body of a `for` loop


<!---------------------------------->
<a name="v0.0.399.2"></a>
## v0.0.399.2

### Panther
- Fixed template type instantiation argument resolution when the type is used as the type of a template expression type argument


<!---------------------------------->
<a name="v0.0.399.1"></a>
## v0.0.399.1

### Panther
- Fixed checking for `comptimeIfCond` and `comptimeSwitchCond`


<!---------------------------------->
<a name="v0.0.399.0"></a>
## v0.0.399.0

### pthr
- Added console argument option `-stdLib`
- Removed console argument option `-noStdLib`

### Panther
- Added explicit types to except parameters
- Fixed missing error diagnostic for failed type checking when the expression is a fluid bool

### Misc
- Updated to [Panther-std v0.0.60.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.60.0)


<!---------------------------------->
<a name="v0.0.398.0"></a>
## v0.0.398.0

### Panther
- Added operator `new` for multi-dimensional arrays
- Added iteration of multi-dimensional arrays
- Added iteration of terminated arrays and array references


<!---------------------------------->
<a name="v0.0.397.1"></a>
## v0.0.397.1

### Panther
- Fixed some printing of types with escape indentifiers


<!---------------------------------->
<a name="v0.0.397.0"></a>
## v0.0.397.0

### Panther
- Added escape identifiers


<!---------------------------------->
<a name="v0.0.396.0"></a>
## v0.0.396.0

### Panther
- Added `@build.PantherBuildConfig.checkedIntegralMath`
- Renamed `@build.PantherBuildConfig.comptimeRunIfPossible` to `@build.PantherBuildConfig.autoComptime`


<!---------------------------------->
<a name="v0.0.395.1"></a>
## v0.0.395.1

### Panther
- Fixed moving members of `this` in overload to `move` and `delete` needing to be in an unsafe scope


<!---------------------------------->
<a name="v0.0.395.0"></a>
## v0.0.395.0

### Panther
- Added comptime array reference `.dimensions()`


<!---------------------------------->
<a name="v0.0.394.3"></a>
## v0.0.394.3

### Panther
- Fixed `def` variables not being accessable in sub-functions


<!---------------------------------->
<a name="v0.0.394.2"></a>
## v0.0.394.2

### Panther
- Fixed missing end-of-file checking


<!---------------------------------->
<a name="v0.0.394.1"></a>
## v0.0.394.1

### Panther
- Fixed check for all allocations made in a comptime function call happening before the check if an error happend

### pthr
- Fixed total time timer not ending on error


<!---------------------------------->
<a name="v0.0.394.0"></a>
## v0.0.394.0

### Panther
- Improved lowering by removing duplicate strings


<!---------------------------------->
<a name="v0.0.393.0"></a>
## v0.0.393.0

### Panther
- Improved performance of tokenization


<!---------------------------------->
<a name="v0.0.392.1"></a>
## v0.0.392.1
- Fixed lowering of aggregate values when the aggregate could be a comptime value but isn't due to `comptimeRunIfPossible` option being off


<!---------------------------------->
<a name="v0.0.392.0"></a>
## v0.0.392.0

### pthr
- Added timings to full verbose mode


<!---------------------------------->
<a name="v0.0.391.0"></a>
## v0.0.391.0

### Panther
- Added comptime operations:
	- Array reference `.size()`
	- Array reference `.data()`
- Fixed comptime operations:
	- Dereference of string literal
	- Unwrap of address-of
- Fixed comptime dereference causing a requirement for a `@panic` implementation
- Fixed comptime `Char as Integral` 


<!---------------------------------->
<a name="v0.0.390.1"></a>
## v0.0.390.1

### Panther
- Fixed upredictable extranous memory allocation in semantic analysis / comptime execution of pointers to global data in comptime function call


<!---------------------------------->
<a name="v0.0.390.0"></a>
## v0.0.390.0

### Panther
- Added `for` / `else`
- Fixed semantic analysis of scope termination with `break` and `continue`
- Fixed `try`/`else` when the function call has multiple returns


<!---------------------------------->
<a name="v0.0.389.0"></a>
## v0.0.389.0

### Panther
- Changed `try`/`else` expressions to `try`/`catch`
- Added `try`/`else` expressions
	- Else is a block that's required to terminate

### Misc
- Updated to [Panther-std v0.0.59.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.59.0)
	

<!---------------------------------->
<a name="v0.0.388.4"></a>
## v0.0.388.4

### Panther
- Fixed comptime function calls with in parameters always calling the copy version


<!---------------------------------->
<a name="v0.0.388.3"></a>
## v0.0.388.3

### Panther
- Fixed assignment `new` when used in `try`/`else` that's semantically initialization


<!---------------------------------->
<a name="v0.0.388.2"></a>
## v0.0.388.2

### Panther
- Fixed assignment `new` when used in `try`/`else`


<!---------------------------------->
<a name="v0.0.388.1"></a>
## v0.0.388.1

### Panther
- Fixed template assignment operator `new`


<!---------------------------------->
<a name="v0.0.388.0"></a>
## v0.0.388.0

### Panther
- Added erroring `copy`, `move`, and `forward`


<!---------------------------------->
<a name="v0.0.387.5"></a>
## v0.0.387.5

### Panther
- Fixed `in` parameters passed to executing comptime function calls


<!---------------------------------->
<a name="v0.0.387.4"></a>
## v0.0.387.4

### Panther
- Added missing checks for intrinsic template type arguments


<!---------------------------------->
<a name="v0.0.387.3"></a>
## v0.0.387.3

### Misc
- Updated to [Panther-std v0.0.58.1](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.58.1)


<!---------------------------------->
<a name="v0.0.387.2"></a>
## v0.0.387.2

### Panther
- Fixed lowering of checked operations when used as a value in a `while` loop


<!---------------------------------->
<a name="v0.0.387.1"></a>
## v0.0.387.1

### Panther
- Fixed call to operator `new` as a runtime value to comptime value if possible when the type isn't trivially deletable


<!---------------------------------->
<a name="v0.0.387.0"></a>
## v0.0.387.0

### Panther
- Added hexadeimal escape sequences


<!---------------------------------->
<a name="v0.0.386.0"></a>
## v0.0.386.0

### Panther
- Removed attribute `#pub`
	- Replaced it with `#priv`
	- Changed the default to public
- Fixed lowering of checking indexers when adding debug information
- Fixed lowering of switches when the condition is a checked expression

### Misc
- Updated to [Panther-std v0.0.58.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.58.0)


<!---------------------------------->
<a name="v0.0.385.0"></a>
## v0.0.385.0

### Panther
- Added `@build.PantherBuildConfig.checkedIndexing`


<!---------------------------------->
<a name="v0.0.384.0"></a>
## v0.0.384.0

### Panther
- Added comptime running if possible for:
	- infix operators
	- prefix operators


<!---------------------------------->
<a name="v0.0.383.0"></a>
## v0.0.383.0

### Panther
- Added `@build.PantherBuildConfig.comptimeRunIfPossible`
- Added comptime running if possible for:
	- operator `new`
	- operator `[]`
	- operator `as`
- Added check that there is at least one target file
- Fixed some comptime array references returned from comptime function calls
- Fixed race condition in comptime operator `new` call


<!---------------------------------->
<a name="v0.0.382.0"></a>
## v0.0.382.0

### Panther
- Added `@makeComptimeBuffer()`
- Fixed implicit conversion of arguments to templated intrinsic function calls


<!---------------------------------->
<a name="v0.0.381.0"></a>
## v0.0.381.0

### Panther
- Renamed "unreachable mode" to "runtime error mode"


<!---------------------------------->
<a name="v0.0.380.0"></a>
## v0.0.380.0

### Panther
- Changed array reference `.data()` to return optional qualified pointer
- Fixed getting comptime value of default initialized array reference
- Fixed lowering of some runtime checks when in panic mode

### Misc
- Updated to [Panther-std v0.0.57.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.57.0)


<!---------------------------------->
<a name="v0.0.379.0"></a>
## v0.0.379.0

### Panther
- Improved semantics of unwrapping optionals
	- Always return a reference to the held value
	- Now returns a concrete value 
- Fixed missing check for `@panic` implementation when using checked optionals on panic mode
- Fixed comptime dereference of an address of expression (`(&x).*`)
- Fixed comptime dereference being considered ephemeral

### Misc
- Updated to [Panther-std v0.0.56.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.56.0)


<!---------------------------------->
<a name="v0.0.378.1"></a>
## v0.0.378.1

### Panther
- Fixed checking that all members of the output parameter of a `new`, `copy`, or `move` are initialized when initialization of members happens within an `if` conditional block


<!---------------------------------->
<a name="v0.0.378.0"></a>
## v0.0.378.0

### Panther
- Added support for target platform `PantherVM`
- Fixed scoping of `try`/`else` statement except parameters

### PCIT_core
- Added target platform `PantherVM`

### Misc
- Updated to [Panther-std v0.0.55.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.55.0)


<!---------------------------------->
<a name="v0.0.377.0"></a>
## v0.0.377.0

### pthr
- Added interpreter for execution of build system, script, and run
- Added console argument option `-jit`

### PIR
- Fixed `ExecutionEngine` executing `@calcPtr` of a struct if the target member has padding before


<!---------------------------------->
<a name="v0.0.376.0"></a>
## v0.0.376.0

### Panther
- Added support for comptime function call values including a pointer to an argument
- Added support for comptime function call values to have a pointer that is pointing to a value at an in-bounds offset

### PIR
- Fixed lowering of some globals arrays that are part of a type that contains a union


<!---------------------------------->
<a name="v0.0.375.0"></a>
## v0.0.375.0

### Panther
- Added union attribute `#manualLifetime`

### Misc
- Updated to [Panther-std v0.0.54.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.54.0)


<!---------------------------------->
<a name="v0.0.374.0"></a>
## v0.0.374.0

### Panther
- Added `@build.PantherBuildConfig.checkedUnion`

### Misc
- Updated to [Panther-std v0.0.53.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.53.0)


<!---------------------------------->
<a name="v0.0.373.0"></a>
## v0.0.373.0

### Panther
- Added comptime union accessor


<!---------------------------------->
<a name="v0.0.372.0"></a>
## v0.0.372.0

### Panther
- Fixed lowering of comptime unions that have pointer values

### PIR
- Added `Union` types


<!---------------------------------->
<a name="v0.0.371.0"></a>
## v0.0.371.0

### Panther
- Added automatic comptime execution of comptime function call expressions that are runtime values
- Improved lowering of aggregate values to have values as global data
- Fixed lowering of some global values

### PIR
- Added raw pointer values
- Fixed lowering of some global values


<!---------------------------------->
<a name="v0.0.370.0"></a>
## v0.0.370.0

### Panther
- Added `@build.PantherBuildConfig.checkedOptional`
- Fixed checking for `@panic` if it's needed in script mode and build mode
- Fixed return type of optional `.extract()` when the held type is a pointer


<!---------------------------------->
<a name="v0.0.369.0"></a>
## v0.0.369.0

### Panther
- Added uninit qualified types for function parameters if the function has attribute `unsafe`

### Misc
- Updated to [Panther-std v0.0.52.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.52.0)


<!---------------------------------->
<a name="v0.0.368.0"></a>
## v0.0.368.0

### Panther
- Added implicit conversion to interface maps, polymorphic interface references, and interface pointer maps


<!---------------------------------->
<a name="v0.0.367.0"></a>
## v0.0.367.0

### Panther
- Changed interface pointer maps to take the type that implements the interface as the target type instead of the interface map

### Misc
- Updated to [Panther-std v0.0.51.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.51.0)


<!---------------------------------->
<a name="v0.0.366.0"></a>
## v0.0.366.0

### Panther
- Added interface pointer maps
- Removed polymorphic deducer interface references
- Fixed `@getTypeID` giving a different value if the type is an alias as compared to the direct type

### Misc
- Updated to [Panther-std v0.0.50.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.50.0)


<!---------------------------------->
<a name="v0.0.365.2"></a>
## v0.0.365.2

### Panther
- Fixed interface map types where the interface is a deducer
- Fixed polymorphic interface reference types where the interface is a deducer
- Fixed implicit conversion of mutable polymorphic interface reference to read-only polymorphic interface reference


<!---------------------------------->
<a name="v0.0.365.1"></a>
## v0.0.365.1

### Panther
- Fixed semantic analysis of functions where a parameters is an interface map where the target interface is a template parameter


<!---------------------------------->
<a name="v0.0.365.0"></a>
## v0.0.365.0
- Improved compilation speed
	- `panther::AST::ASTBuffer`


<!---------------------------------->
<a name="v0.0.364.0"></a>
## v0.0.364.0
- Improved compilation speed
	- `panther::sema::SemaBuffer`


<!---------------------------------->
<a name="v0.0.363.1"></a>
## v0.0.363.1

### Panther
- Fixed stalling with some nested non-local `when` statements


<!---------------------------------->
<a name="v0.0.363.0"></a>
## v0.0.363.0

### Panther
- Added `wasmMemorGrow()`
- Added `wasmMemorSize()`
- Fixed returning of pointers from comptime function execution when targeting a 32-bit pointer architecture

### Misc
- Updated to [Evo v1.40.2](https://github.com/12Thanjo/Evo/blob/main/CHANGELOG.md#v1.40.2)


<!---------------------------------->
<a name="v0.0.362.0"></a>
## v0.0.362.0

### PIR
- Added support for `ExecutionEngine` when targeting a 32-bit pointer architecture

### Misc
- Updated to [Evo v1.40.1](https://github.com/12Thanjo/Evo/blob/main/CHANGELOG.md#v1.40.1)


<!---------------------------------->
<a name="v0.0.361.0"></a>
## v0.0.361.0

### Panther
- Added target architectures `WASM32` and `WASM64_P32`
	- NOTE: comptime execution using pointers will not work properly when targeting these architectures, yet
- Added target platform `FREESTANDING`
- Fixed external declarations of `@ctAlloc` and `@ctDealloc` being emitted to outputs
- Fixed lowering of deleted functions

### Plnk
- Added basic linking for Wasm

### Misc
- Updated to [Panther-std v0.0.49.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.49.0)


<!---------------------------------->
<a name="v0.0.360.0"></a>
## v0.0.360.0

### Panther
- Changed syntax of interfaces to same as other types
- Replaced interface attribute `#polymorphic` with `#nonPolymorphic` (default is now swapped)

### Misc
- Updated to [Panther-std v0.0.48.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.48.0)


<!---------------------------------->
<a name="v0.0.359.1"></a>
## v0.0.359.1

### Panther
- Fixed `unreachable` messages


<!---------------------------------->
<a name="v0.0.359.0"></a>
## v0.0.359.0

### Panther
- Added string escape sequence `\e`
- Fixed emitting diagnostic when there's a circular dependency that requires the comptime lowering of a symbol

### Misc
- Updated to [Panther-std v0.0.47.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.47.0)


<!---------------------------------->
<a name="v0.0.358.0"></a>
## v0.0.358.0

### Panther
- Added `@ctAlloc()`
- Added `@ctAllocResize()`
- Added `@ctAllocDealloc()`
- Renamed `@comptimePrint()` to `@ctPrint()`
- Renamed `@comptimePrintln()` to `@ctPrintln()`
- Fixed lowering of interface v-tables when a function has attribute `#ct`

### Misc
- Updated to [Panther-std v0.0.46.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.46.0)


<!---------------------------------->
<a name="v0.0.357.0"></a>
## v0.0.357.0

### Panther
- Added `@getIntegerTypeID()`
- Added `@ctGetIntegerTypeID()`
- Fixed incorrect checking for comptime/runtime expression calls of intrinsic function call

### PIR
- Fixed execution engine calling of registered functions
	- Passing parameters incorrectly
	- Returning values incorrectly

### Misc
- Updated to [Panther-std v0.0.45.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.45.0)


<!---------------------------------->
<a name="v0.0.356.0"></a>
## v0.0.356.0

### Panther
- Added optional `unreachable` message
- Added `@pthr.UnreachableMode`

### Misc
- Updated to [Panther-std v0.0.44.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.44.0)


<!---------------------------------->
<a name="v0.0.355.0"></a>
## v0.0.355.0

### Panther
- Added interfaces to `@pthr`
	- `IIterableCT`
	- `IIterableRefCT`
	- `IIterableMutRefCT`
	- `IIteratorCT`
	- `IMutIteratorCT`

### Misc
- Updated to [Panther-std v0.0.43.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.43.0)


<!---------------------------------->
<a name="v0.0.354.2"></a>
## v0.0.354.2

### Panther
- Fixed semantic analysis of polymorphic interface reference function call `try`/`else` statement
- Fixed lowering of optional null check when wrapped type is not a pointer and not a primitive type
- Fixed lowering of `try`/`else` statements when the `else` block is terminated


<!---------------------------------->
<a name="v0.0.354.1"></a>
## v0.0.354.1

### Panther
- Fixed lowering of interface call expressions with implicit RVO
- Fixed lowering of discarding value of interface function call expression


<!---------------------------------->
<a name="v0.0.354.0"></a>
## v0.0.354.0

### Misc
- Updated to [Panther-std v0.0.42.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.42.0)


<!---------------------------------->
<a name="v0.0.353.7"></a>
## v0.0.353.7

### Panther
- Fixed semantic analysis of template functions that have parameter types that use the template type parameters in some cases
- Fixed lowering of `@numAlignBytes`


<!---------------------------------->
<a name="v0.0.353.6"></a>
## v0.0.353.6

### Panther
- Fixed stack overflow in debug build in lowering


<!---------------------------------->
<a name="v0.0.353.5"></a>
## v0.0.353.5

### Panther
- Fixed semantic analysis of the values `def` variables that don't have encapsulating symbols


<!---------------------------------->
<a name="v0.0.353.4"></a>
## v0.0.353.4

### Panther
- Fixed tracking of uninitialized qualified pointers for some methods of initialization


<!---------------------------------->
<a name="v0.0.353.3"></a>
## v0.0.353.3

### Panther
- Fixed missing source location meta for calling operator `delete`


<!---------------------------------->
<a name="v0.0.353.2"></a>
## v0.0.353.2

### PIR
- Fixed stack overflow in lowering meta types with circular dependency


<!---------------------------------->
<a name="v0.0.353.1"></a>
## v0.0.353.1

### Panther
- Fixed parsing of template arguments in some contexts considering some expressions as types


<!---------------------------------->
<a name="v0.0.353.0"></a>
## v0.0.353.0

### Panther
- Fixed assert in semantic analysis of `try`/`else` statement

### Misc
- Updated to [Panther-std v0.0.41.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.41.0)


<!---------------------------------->
<a name="v0.0.352.0"></a>
## v0.0.352.0

### Misc
- Updated to [Panther-std v0.0.40.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.40.0)


<!---------------------------------->
<a name="v0.0.351.4"></a>
## v0.0.351.4

### Panther
- Fixed missing check in parsing that a statement is a valid kind


<!---------------------------------->
<a name="v0.0.351.3"></a>
## v0.0.351.3

### Panther
- Fixed calling a function where a parameter is a struct template instantiation with an argument being an anonymous deducer


<!---------------------------------->
<a name="v0.0.351.2"></a>
## v0.0.351.2

### Panther
- Fixed emitting error diagnostic that a struct needs to be instantiated when the struct is defines in a different file
- Fixed emitting error diagnostic that a struct needs to be instantiated when the struct is a struct alias


<!---------------------------------->
<a name="v0.0.351.1"></a>
## v0.0.351.1

### Panther
- Fixed automatic deletion of output parameters on `error`
- Fixed lowering of functions with output parameters having unused loads of the output parameters
- Fixed checking of correct number of except parameters in `try`/`else` expression


<!---------------------------------->
<a name="v0.0.351.0"></a>
## v0.0.351.0

### Panther
- Added default initialization of struct members with explicit default values in initializer operators


<!---------------------------------->
<a name="v0.0.350.1"></a>
## v0.0.350.1

### Panther
- Fixed name mangling of PIR meta type names


<!---------------------------------->
<a name="v0.0.350.0"></a>
## v0.0.350.0

### Misc
- Updated to [Panther-std v0.0.39.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.39.0)


<!---------------------------------->
<a name="v0.0.349.1"></a>
## v0.0.349.1

### PIR
- Fixed lowering of metadata when a subscope metadata points to a function metadata that is not associated with a function


<!---------------------------------->
<a name="v0.0.349.0"></a>
## v0.0.349.0

### Panther
- Improved mutability semantics of polymorphic deducer interface references


<!---------------------------------->
<a name="v0.0.348.4"></a>
## v0.0.348.4

### Panther
- Fixed diagnostics of failing to match function overload if some overloads fail template instantiation while others pass or aren't template


<!---------------------------------->
<a name="v0.0.348.3"></a>
## v0.0.348.3

### Panther
- Fixed missing check for no matching operator `new` when implicitly converting
- Fixed missing check that implicit conversion with operator `new` is implicit
- Fixed missing check that implicit conversion with operator `new` has valid unsafe status
- Fixed missing check that implicit conversion with operator `new` is accessible if it has attribute `#priv`


<!---------------------------------->
<a name="v0.0.348.2"></a>
## v0.0.348.2

### Panther
- Fixed "Templated type needs to be instantiated" diagnostic message when the type is a struct template alias


<!---------------------------------->
<a name="v0.0.348.1"></a>
## v0.0.348.1

### Panther
- Fixed checking of methods for `impl`

### Misc
- Updated to [Panther-std v0.0.38.1](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.38.1)


<!---------------------------------->
<a name="v0.0.348.0"></a>
## v0.0.348.0

### Panther
- Added polymorphic deducer interface references


<!---------------------------------->
<a name="v0.0.347.0"></a>
## v0.0.347.0

### Panther
- Added variadic parameter expansion
- Fixed semantic analysis of member calls on non-method member functions


<!---------------------------------->
<a name="v0.0.346.0"></a>
## v0.0.346.0

### Panther
- Improved function overload resolution when multiple overloads have deducers and at least some have qualifiers


<!---------------------------------->
<a name="v0.0.345.3"></a>
## v0.0.345.3

### Panther
- Fixed the underlying type of `Char` and `WChar` being considered unsigned


<!---------------------------------->
<a name="v0.0.345.2"></a>
## v0.0.345.2

### Panther
- Fixed implicit conversion of function template arguments


<!---------------------------------->
<a name="v0.0.345.1"></a>
## v0.0.345.1

### Panther
- Fixed lowering of template functions where the type of a template is a type template arg


<!---------------------------------->
<a name="v0.0.345.0"></a>
## v0.0.345.0

### Panther
- Added templated operator `new`


<!---------------------------------->
<a name="v0.0.344.0"></a>
## v0.0.344.0

### Panther
- Improved function overload resolution when multiple overloads have deducers
	- prefers fewer deducers
	- prefers more specific deducers


<!---------------------------------->
<a name="v0.0.343.1"></a>
## v0.0.343.1

### Panther
- Fixed race condition in semantic analysis of function calls where a parameter is a struct type and the argument is implicitly converted


<!---------------------------------->
<a name="v0.0.343.0"></a>
## v0.0.343.0

### Panther
- Improved function overload resolution by prefering non-templates over templates


<!---------------------------------->
<a name="v0.0.342.3"></a>
## v0.0.342.3

### Panther
- Fixed semantic analysis of variadic methods


<!---------------------------------->
<a name="v0.0.342.2"></a>
## v0.0.342.2

### Panther
- Fixed diagnostic message for conversion of fluid booleans
- Fixed operator `as` for fluid booleans
- Fixed semantic analysis of unrolled for loops


<!---------------------------------->
<a name="v0.0.342.1"></a>
## v0.0.342.1

### Panther
- Fixed semantic analysis of constructing a polymorphic interface with one method
- Fixed lowering of calling of polymorphic interfaces with one method


<!---------------------------------->
<a name="v0.0.342.0"></a>
## v0.0.342.0

### Panther
- Added warning `comptimeSwitchCond`


<!---------------------------------->
<a name="v0.0.341.0"></a>
## v0.0.341.0

### Misc
- Updated to [Panther-std v0.0.38.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.38.0)


<!---------------------------------->
<a name="v0.0.340.0"></a>
## v0.0.340.0

### Panther
- Added intrinsic function `@setNonCompileModuleName`
- Fixed missing check for empty package name

### Misc
- Updated to [Panther-std v0.0.37.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.37.0)


<!---------------------------------->
<a name="v0.0.339.0"></a>
## v0.0.339.0

### Misc
- Updated to [Panther-std v0.0.36.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.36.0)


<!---------------------------------->
<a name="v0.0.338.2"></a>
## v0.0.338.2

### Panther
- Fixed lowering of vtables having the wrong linkage


<!---------------------------------->
<a name="v0.0.338.1"></a>
## v0.0.338.1

### PCIT_core
- Fixed race condition in `ThreadPool`


<!---------------------------------->
<a name="v0.0.338.0"></a>
## v0.0.338.0

### Misc
- Updated to [Panther-std v0.0.35.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.35.0)


<!---------------------------------->
<a name="v0.0.337.4"></a>
## v0.0.337.4

### Panther
- Fixed missing `@pthr.OptMode.SPEED_AGRESSIVE`

### PCIT_core
- Fixed `ThreadPool::waitUntilDoneWorking` returning the wrong result


<!---------------------------------->
<a name="v0.0.337.3"></a>
## v0.0.337.3

### Panther
- Fixed termination checking for `if` conditionals


<!---------------------------------->
<a name="v0.0.337.2"></a>
## v0.0.337.2

### Panther
- Fixed semantic analysis of `if` without an `else`


<!---------------------------------->
<a name="v0.0.337.1"></a>
## v0.0.337.1

### Panther
- Fixed race condition in `when` / `when` `switch` that's in non-local scope


<!---------------------------------->
<a name="v0.0.337.0"></a>
## v0.0.337.0

### Panther
- Renamed builtin interfaces
	- `Iterable`         -> `IIterable`
	- `IterableRT`       -> `IIterableRT`
	- `IterableRef`      -> `IIterableRef`
	- `IterableRefRT`    -> `IIterableRefRT`
	- `IterableMutRef`   -> `IIterableMutRef`
	- `IterableMutRefRT` -> `IIterableMutRefRT`
	- `Iterator`         -> `IIterator`
	- `IteratorRT`       -> `IIteratorRT`
	- `MutIterator`      -> `IMutIterator`
	- `MutIteratorRT`    -> `IMutIteratorRT`

### Misc
- Updated to [Panther-std v0.0.34.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.34.0)


<!---------------------------------->
<a name="v0.0.336.4"></a>
## v0.0.336.4

### Panther
- Fixed termination determining after a `try`/`else` expression


<!---------------------------------->
<a name="v0.0.336.3"></a>
## v0.0.336.3

### Panther
- Fixed semantic analysis of operator `as` of fluid values to invalid types
- Fixed semantic analysis of operator `as` of fluid values to alias types


<!---------------------------------->
<a name="v0.0.336.2"></a>
## v0.0.336.2

### Panther
- Fixed static analysis of static interface calls in some cases incorrectly type checking `this`


<!---------------------------------->
<a name="v0.0.336.1"></a>
## v0.0.336.1

### Panther
- Fixed lowering of polymorphic interfaces calls always passing parameters by pointer


<!---------------------------------->
<a name="v0.0.336.0"></a>
## v0.0.336.0

### Panther
- Added `try`/`else` function calls when the function returns multiple values


<!---------------------------------->
<a name="v0.0.335.3"></a>
## v0.0.335.3

### Panther
- Fixed lowering of debug `unreachable` missing debug info
- Fixed lowering of complete `switch` panic missing debug info


<!---------------------------------->
<a name="v0.0.335.2"></a>
## v0.0.335.2

### Panther
- Fixed using global variables from builtin modules as a runtime value


<!---------------------------------->
<a name="v0.0.335.1"></a>
## v0.0.335.1

### Panther
- Fixed stalling when doing semantic analysis of comptime polymorphic interface call

### PCIT_core
- Fixed `ThreadPool` never finishing working if there are fewer tasks than threads
- Fixed `ThreadPool` not doing work when there's only 1 task and more than 1 thread


<!---------------------------------->
<a name="v0.0.335.0"></a>
## v0.0.335.0

### Panther
- Removed warning `explicitAlignSameAsImplicit`

### Misc
- Updated to [Panther-std v0.0.33.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.33.0)


<!---------------------------------->
<a name="v0.0.334.2"></a>
## v0.0.334.2

### PCIT_core
- Fixed race condition in and improved performance of `ThreadPool`

### Misc
- Updated to [Evo v1.40.0](https://github.com/12Thanjo/Evo/blob/main/CHANGELOG.md#v1.40.0)


<!---------------------------------->
<a name="v0.0.334.1"></a>
## v0.0.334.1

### PCIT_core
- Fixed race conditon in iteration of `SyncLinearStepAlloc`


<!---------------------------------->
<a name="v0.0.334.0"></a>
## v0.0.334.0

### Panther
- Added `when` `switch` in local scope


<!---------------------------------->
<a name="v0.0.333.0"></a>
## v0.0.333.0

### Panther
- Renamed `@pthr.Mode` to `@pthr.CompilerMode`
- Renamed `@config.mode` to `@config.compilerMode`
- Added `@pthr.Mode`
- Added `@config.mode`


<!---------------------------------->
<a name="v0.0.332.3"></a>
## v0.0.332.3

### PCIT_core
- Fixed iteration of `StepAlloc` when element ID 0 was erased


<!---------------------------------->
<a name="v0.0.332.2"></a>
## v0.0.332.2

### Panther
- Fixed race condition in semantic analysis of instantiations of templated functions when that overload is selected


<!---------------------------------->
<a name="v0.0.332.1"></a>
## v0.0.332.1

### Misc
- Fixed windows libc headers to work in C++ mode


<!---------------------------------->
<a name="v0.0.332.0"></a>
## v0.0.332.0

### Panther
- Added support for local variables with attribute `#global`
- Fixed comptime only functions and external function from being emitted


<!---------------------------------->
<a name="v0.0.331.3"></a>
## v0.0.331.3

### Misc
- Fixed memory leak in `llvmint::Module`


<!---------------------------------->
<a name="v0.0.331.2"></a>
## v0.0.331.2

### pthr
- Fixed AST printing of:
	- Character literals
	- unsafe statements
	- try/else expressions
	- asm expressions
	- Variable value kind


<!---------------------------------->
<a name="v0.0.331.1"></a>
## v0.0.331.1

### Misc
- Fixed race condition in semantic analysis of using comptime functions
- Fixed memory leak in `llvmint::LLVMContext`
- Updated to [Panther-std v0.0.31.1](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.31.1)


<!---------------------------------->
<a name="v0.0.331.0"></a>
## v0.0.331.0

### Panther
- Added deletion of variables
- Fixed race condition in non-local statements that were passed by when conditionals / when switches
	- Fixed regression in `v0.0.327.3`

### Misc
- Updated to [Panther-std v0.0.31.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.31.0)


<!---------------------------------->
<a name="v0.0.330.4"></a>
## v0.0.330.4

### Panther
- Fixed semantic analysis of not-default comptime `new`


<!---------------------------------->
<a name="v0.0.330.3"></a>
## v0.0.330.3

### Panther
- Fixed lowering of function pointer types always having the fast calling convention


<!---------------------------------->
<a name="v0.0.330.2"></a>
## v0.0.330.2

### Panther
- Fixed missing check if `@panic` is needed


<!---------------------------------->
<a name="v0.0.330.1"></a>
## v0.0.330.1

### Panther
- Fixed race condition of semantic analysis of accessors of expressions of type pointer of struct, enum, or union


<!---------------------------------->
<a name="v0.0.330.0"></a>
## v0.0.330.0

### Panther
- Added `@pthr.Platform.LINUX`
- Fixed race condition in semantic analysis of type accessor
- Fixed operator `as` for integral extension

### PIR
- Fixed lowering of `@asm` statements

### Plnk
- Added basic linking for Linux

### Misc
- Updated to [Panther-std v0.0.30.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.30.0)


<!---------------------------------->
<a name="v0.0.329.4"></a>
## v0.0.329.4

### Panther
- Fixed race condition in semantic analysis of interface accessors


<!---------------------------------->
<a name="v0.0.329.3"></a>
## v0.0.329.3

### Misc
- Renamed builds:
	- "Release" -> "Optimize"
	- "ReleaseDist" -> "Release"


<!---------------------------------->
<a name="v0.0.329.2"></a>
## v0.0.329.2

### Panther
- Fixed race condition in semantic analysis when using an alias of a struct, union, or enum


<!---------------------------------->
<a name="v0.0.329.1"></a>
## v0.0.329.1

### pthr
- Improved file paths in diagnostics to work better with external tools
- Fixed file paths in diagnostics when using option `-noColor`

### Misc
- Updated to Evo `v1.39.3`


<!---------------------------------->
<a name="v0.0.329.0"></a>
## v0.0.329.0

### Panther
- Added `@comptimePrint` and `@comptimePrintln`
- Fixed race condition in semantic analysis of comptime functions with `unreachable` or a `switch` that's complete without an else

### PIR
- Added registering external functions to `ExecutionEngine`

### Misc
- Updated to [Panther-std v0.0.29.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.29.0)


<!---------------------------------->
<a name="v0.0.328.2"></a>
## v0.0.328.2

### Panther
- Fixed race condition in lowering of usage of struct debug info 


<!---------------------------------->
<a name="v0.0.328.1"></a>
## v0.0.328.1

### PCIT_core
- Fixed race condition in `MapAlloc.getExisting()`


<!---------------------------------->
<a name="v0.0.328.0"></a>
## v0.0.328.0

### Panther
- Removed automatic adding of executable entry function (now added to std.compiler-rt)
- Fixed usage of comptime conversion to optional
- Fixed comptime unwrap
- Fixed comptime dereference
- Fixed condition in when switch not requiring comptime

### Misc
- Updated to [Panther-std v0.0.28.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.28.0)


<!---------------------------------->
<a name="v0.0.327.4"></a>
## v0.0.327.4

### Panther
- Fixed missing error message when using `@entry` when there's no function with attribute `#entry`
- Fixed missing check for functionws with attribute `#entry`


<!---------------------------------->
<a name="v0.0.327.3"></a>
## v0.0.327.3

### Panther
- Fixed race condition in non-local statements that were passed by when conditionals / when switches


<!---------------------------------->
<a name="v0.0.327.2"></a>
## v0.0.327.2

### Panther
- Fixed function redefinition error diagnostics


<!---------------------------------->
<a name="v0.0.327.1"></a>
## v0.0.327.1

### Panther
- Fixed when switches inside a when conditional branch that isn't taken incorrectly compiling all cases


<!---------------------------------->
<a name="v0.0.327.0"></a>
## v0.0.327.0

### Panther
- Added `@pthr.WindowsSubsystem`
- Added `@config.windowsSubsystem`
- Added `@pthr.Mode.COMPILE_RUN`
- Renamed `@pthr.Mode.SCRIPTING` to `@pthr.Mode.SCRIPT`
- Renamed `@pthr.Mode.BUILD_SYSTEM` to `@pthr.Mode.BUILD`
- Fixed race condition when using builtin enums
- Fixed comptime optional null checking

### pthr
- Renamed `run` action to `script`
	- Default file is now "./script.pthr"


<!---------------------------------->
<a name="v0.0.326.0"></a>
## v0.0.326.0

### Panther
- Added `@build.BuildExecutableOutput.linkPaths`


<!---------------------------------->
<a name="v0.0.325.0"></a>
## v0.0.325.0

### Panther
- Added function attribute `#naked`

### PIR
- Fixed lowering of `@asm` 


<!---------------------------------->
<a name="v0.0.324.1"></a>
## v0.0.324.1

### Panther
- Fixed AST printing of asm expressions / statements

### PIR
- Fixed backend management of extracting values from `@asm` expressions being unique every time


<!---------------------------------->
<a name="v0.0.324.0"></a>
## v0.0.324.0

### Panther
- Added `@asm` statements / expression (inline assembly)

### PIR
- Added `@asm` instructions


<!---------------------------------->
<a name="v0.0.323.0"></a>
## v0.0.323.0

### Panther
- Added `@build.CFamilyHeader.systemIncludeDirectories`
- Added `@build.CFamilyHeader.includeDirectories`
- Fixed various issue with importing c-family headers
- Fixed lowering of debug info of `CLongDouble`

### pthr
- Fixed c-family header lookup not using working directory


<!---------------------------------->
<a name="v0.0.322.1"></a>
## v0.0.322.1

### Panther
- Fixed missing checks for type of condition value in global `when switch`


<!---------------------------------->
<a name="v0.0.322.0"></a>
## v0.0.322.0

### Panther
- Added global `when switch`

### Misc
- Updated to [Panther-std v0.0.27.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.27.0)


<!---------------------------------->
<a name="v0.0.321.0"></a>
## v0.0.321.0

### Panther
- Added function attribute `#rt`
- Added `@isRuntimeDefaultInitializable`
- Added `@isRuntimeDeletable`
- Added `@isRuntimeCopyable`
- Added `@isRuntimeMovable`
- Added `@isRuntimeComparable`


<!---------------------------------->
<a name="v0.0.320.0"></a>
## v0.0.320.0

### pthr
- Fixed linking issue in build system

### Misc
- Updated to [Panther-std v0.0.26.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.26.0)


<!---------------------------------->
<a name="v0.0.319.4"></a>
## v0.0.319.4

### Panther
- Fixed semantic analysis of types with qualifiers where the base is an alias
- Fixed printing of type aliases in diagnostics


<!---------------------------------->
<a name="v0.0.319.3"></a>
## v0.0.319.3

### Panther
- Fixed lowering of `Char` values


<!---------------------------------->
<a name="v0.0.319.2"></a>
## v0.0.319.2

### Panther
- Fixed type checking of array reference types not considering element type


<!---------------------------------->
<a name="v0.0.319.1"></a>
## v0.0.319.1

### Panther
- Fixed type checking for non-prmimitive non-optional types recieving value `null`
- Fixed `{FLUID INTEGRAL} as Char`


<!---------------------------------->
<a name="v0.0.319.0"></a>
## v0.0.319.0

### Panther
- Added `RawPtr` accepting `null`
- Fixed `RawPtr as RawPtr` (including distinct aliases) being considered unsafe


<!---------------------------------->
<a name="v0.0.318.6"></a>
## v0.0.318.6

### Panther
- Fixed attribute `#pub` not being allowed on extern functions


<!---------------------------------->
<a name="v0.0.318.5"></a>
## v0.0.318.5

### Panther
- Fixed comptime checking within `#rtDiff` functions


<!---------------------------------->
<a name="v0.0.318.4"></a>
## v0.0.318.4

### Panther
- Fixed checking of correct number of except arguments


<!---------------------------------->
<a name="v0.0.318.3"></a>
## v0.0.318.3

### PIR
- Fixed race conditions and/or invalid behavior for optimization passes with context


<!---------------------------------->
<a name="v0.0.318.2"></a>
## v0.0.318.2

### Panther
- Fixed alias of interface not properly being considered an interface in `impl` and interface map
- Fixed global variable values being used in `when` conditionals


<!---------------------------------->
<a name="v0.0.318.1"></a>
## v0.0.318.1

### Panther
- Fixed lowering of getting address of string literal

### PIR
- Fixed `removeUnusedStmts` optimization pass when using `@branch`, `@phi`, and `@switch` statements


<!---------------------------------->
<a name="v0.0.318.0"></a>
## v0.0.318.0

### Panther
- Added primitive type `Bool32`

### PIR
- Added type `Bool32`
- Added literals `true32` and `false32`


<!---------------------------------->
<a name="v0.0.317.0"></a>
## v0.0.317.0

### Panther
- Added `@pthr.OptMode`
- Added `@build.PantherBuildConfig.title`
- Added `@build.PantherBuildConfig.architecture`
- Added `@build.PantherBuildConfig.platform`
- Added `@build.PantherBuildConfig.optMode`
- Added `@config.optMode`
- Added `@config.includeDebugInfo`
- Fixed crashing in semantic analysis of type accessors when the type is not panther source type and the member doesn't exist

### PIR
- Fixed lowering of global variables always having external linkage
- Fixed `removeUnusedStmts` and `instCombine` optimization passes for a number of instructions


<!---------------------------------->
<a name="v0.0.316.0"></a>
## v0.0.316.0

### Panther
- Fixed lowering entry when not adding debug info

### Misc
- Added build target `ReleaseDist` fully


<!---------------------------------->
<a name="v0.0.315.0"></a>
## v0.0.315.0

### Panther
- Added `@options`
- Added `@build.PackageOptionValue`
- Added `@build.PackageOption`
- Renamed many types in `@build`
	- `PantherBuildConfigCFamilyHeader`    -> `CFamilyHeader`
	- `PantherBuildConfigDirectory`        -> `PantherDirectory`
	- `PantherBuildConfigOutput`           -> `BuildOutput`
	- `PantherBuildConfigPackage`          -> `PantherPackage`
	- `PantherBuildConfigTokensOutput`     -> `BuildTokensOutput`
	- `PantherBuildConfigASTOutput`        -> `BuildASTOutput`
	- `PantherBuildConfigPIROutput`        -> `BuildPIROutput`
	- `PantherBuildConfigLLVMIROutput`     -> `BuildLLVMIROutput`
	- `PantherBuildConfigAssemblyOutput`   -> `BuildAssemblyOutput`
	- `PantherBuildConfigObjectOutput`     -> `BuildObjectOutput`
	- `PantherBuildConfigExecutableOutput` -> `BuildExecutableOutput`


<!---------------------------------->
<a name="v0.0.314.1"></a>
## v0.0.314.1

### Panther
- Fixed calculating sizes of various types


<!---------------------------------->
<a name="v0.0.314.0"></a>
## v0.0.314.0

### Panther
- Added builtin module `@config`
	- `@config.mode`
	- `@config.architecture`
	- `@config.platform`
- Added `@pthr.Mode`
- Added `@pthr.Architecture`
- Added `@pthr.Platform`


<!---------------------------------->
<a name="v0.0.313.0"></a>
## v0.0.313.0

### Panther
- Added `@compilerExecutableDirectory()`
- Added `@compileWorkingDirectory()`

### Misc
- Updated to [Panther-std v0.0.25.2](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.25.2)


<!---------------------------------->
<a name="v0.0.312.1"></a>
## v0.0.312.1

### pthr
- Fixed crashing when the path of a package given by the build system is invalid


<!---------------------------------->
<a name="v0.0.312.0"></a>
## v0.0.312.0

### Panther
- Added support for implicit conversion to deducer types
- Fixed function overload resolution when a parameter is a deducer and the deduced type is an non-distinct alias
- Fixed some intrinsic functions not being allowed in script mode
	- `@abort()`
	- `@breakpoint()`
	- `@panic()`
	- `@isComptime()`

### pthr
- Added console argument option `-noStdLib`
- Fixed action `run`


<!---------------------------------->
<a name="v0.0.311.0"></a>
## v0.0.311.0

### Panther
- Added extern function declarations
- Added `@pthr.Language`

### pthr
- Improved verbose messages
- Fixed not calculating relative paths correctly


<!---------------------------------->
<a name="v0.0.310.0"></a>
## v0.0.310.0

### Panther
- Added explicit function types
- Fixed returning function pointer from a comptime function at comptime
- Fixed race condition with function pointers at comptime
- Fixed calling function pointers that have a type of an alias


<!---------------------------------->
<a name="v0.0.309.0"></a>
## v0.0.309.0

### Panther
- Added function pointers


<!---------------------------------->
<a name="v0.0.308.0"></a>
## v0.0.308.0

### pthr
- Added console arguments
	- Actions:
		- build
		- run
		- version
		- help
	- Options
		- `-no-color`
		- `-v`
		- `-workDir`


<!---------------------------------->
<a name="v0.0.307.0"></a>
## v0.0.307.0

### Panther
- Added `@build.PantherBuildConfigObjectOutput`
- Added `@build.PantherBuildConfigAssemblyOutput`
- Added `@build.PantherBuildConfigLLVMIROutput`
- Added `@build.PantherBuildConfigPIROutput`
- Added `@build.PantherBuildConfigASTOutput`
- Added `@build.PantherBuildConfigTokensOutput`
- Added `@build.PantherBuildConfigExecutableOutput.path`
- Added `@build.PantherBuildConfigExecutableOutput.objectPath`

### PIR
- Fixed `ModulePrinter` adding null-terminators after every character in a global string


<!---------------------------------->
<a name="v0.0.306.1"></a>
## v0.0.306.1

### Panther
- Fixed array references being considered trivially default initializable


<!---------------------------------->
<a name="v0.0.306.0"></a>
## v0.0.306.0

### Panther
- Added struct attribute `#align`
- Added warning "explicitAlignSameAsImplicit"
- Added `@numAlignBytes`
- Fixed alignment of unions
- Fixed `@build.PackageWarningSettings` not having attribute `#ordered`

### PIR
- Added `union` type
- Added struct attribute `#align`

### Misc
- Updated to [Panther-std v0.0.25.1](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.25.1)


<!---------------------------------->
<a name="v0.0.305.0"></a>
## v0.0.305.0

### Panther
- Replaced `@build.PantherBuildConfigExecutableOutput.isWindowed` with `@build.PantherBuildConfigExecutableOutput.isConsole`


<!---------------------------------->
<a name="v0.0.304.0"></a>
## v0.0.304.0

### Panther
- Added `@build.PantherBuildConfigOutput`
- Added `@build.PantherBuildConfigExecutableOutput`
- Changed type of `@build.PantherBuildConfig.output` to `@build.PantherBuildConfigOutput`
- Fixed union designated initializers when the target union type is a type alias

### Misc
- Updated to [Panther-std v0.0.25.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.25.0)


<!---------------------------------->
<a name="v0.0.303.1"></a>
## v0.0.303.1

### Panther
- Fixed race condition in lowering of structs, enums, and unions


<!---------------------------------->
<a name="v0.0.303.0"></a>
## v0.0.303.0

### Panther
- Added function attribute `#callConv`
- Added `@pthr.CallingConvention`

### PIR
- Added `WIN_API` calling convention


<!---------------------------------->
<a name="v0.0.302.2"></a>
## v0.0.302.2

### Panther
- Fixed race condition in semantic analysis of template functions
- Fixed other race condition


<!---------------------------------->
<a name="v0.0.302.1"></a>
## v0.0.302.1

### Panther
- Fixed race condition in semantic analysis when using user-defined builtin symbol
- Fixed potential memory corruption issue in tokenization


<!---------------------------------->
<a name="v0.0.302.0"></a>
## v0.0.302.0

### Panther
- Added intrinsic functions:
	- `@isIntegral`
	- `@isUnsignedIntegral`
	- `@isSignedIntegral`
	- `@isFloatingPoint`
	- `@isPointer`
- Fixed deleted template function overloads

### Misc
- Updated to [Panther-std v0.0.24.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.24.0)


<!---------------------------------->
<a name="v0.0.301.4"></a>
## v0.0.301.4

### Panther
- Fixed semantic analysis of template functions with a `this` parameter


<!---------------------------------->
<a name="v0.0.301.3"></a>
## v0.0.301.3

### Panther
- Fixed ordering template arguments of `@atomicRMW`


<!---------------------------------->
<a name="v0.0.301.2"></a>
## v0.0.301.2

### Panther
- Fixed semantic analysis of type accessors of builtin types


<!---------------------------------->
<a name="v0.0.301.1"></a>
## v0.0.301.1

### Panther
- Fixed race condition in deleting function overloads


<!---------------------------------->
<a name="v0.0.301.0"></a>
## v0.0.301.0

### Panther
- Added deleting of function overloads


<!---------------------------------->
<a name="v0.0.300.2"></a>
## v0.0.300.2

### Panther
- Fixed lowering of builtin symbols when including debug info


<!---------------------------------->
<a name="v0.0.300.1"></a>
## v0.0.300.1

### Panther
- Fixed stall caused by a symbol depending on a `when` conditional chain (2 or more) that never enters


<!---------------------------------->
<a name="v0.0.300.0"></a>
## v0.0.300.0

### Panther
- Added optional messages to deleted special members


<!---------------------------------->
<a name="v0.0.299.3"></a>
## v0.0.299.3

### Panther
- Fixed semantic analysis of termination in `try`/`else` expressions and statements
- Fixed missing value state checks at end of `try`/`else` statements
- Fixed value state tracking incorrectly erroring when an initialized variable is assigned to in a sub-scope


<!---------------------------------->
<a name="v0.0.299.2"></a>
## v0.0.299.2

### Panther
- Fixed lowering of functions returns not `Void`, and error returns `Void`


<!---------------------------------->
<a name="v0.0.299.1"></a>
## v0.0.299.1

### Panther
- Fixed lowering of functions with 0 parameters, returns `Void`, and error returns `Void`


<!---------------------------------->
<a name="v0.0.299.0"></a>
## v0.0.299.0

### Panther
- Moved cFamilyHeader member from `@build.PantherBuildConfigPackage` to `@build.PantherBuildConfig`
- Fixed adding debug info of symbols from c-family headers


<!---------------------------------->
<a name="v0.0.298.0"></a>
## v0.0.298.0

### Panther
- Improved build system
	- Now executes while building panther code
	- Allows the build system to run multiple builds
- Added `@build.PantherBuildConfigPackage`
- Added `@build.PantherBuildConfigDirectory`
- Added `@build.PantherBuildConfigCFamilyHeader`
- `@createPantherBuild` now returns `Bool` - `true` if was successful
- Removed `@build.PackageID`
- Removed intrinsic functions:
	- `@buildSetStdLibPackage`
	- `@buildCreatePackage`
	- `@buildAddSourceFile`
	- `@buildAddSourceDirectory`
	- `@buildAddCHeaderFile`
	- `@buildAddCPPHeaderFile`


<!---------------------------------->
<a name="v0.0.297.0"></a>
## v0.0.297.0

### Panther
- Added `@build.PantherBuildConfig`
- Added `@createPantherBuild`
- Removed `@buildSetNumThreads`
- Removed `@buildSetAddDebugInfo`
- Removed `@buildSetOutput`


<!---------------------------------->
<a name="v0.0.296.0"></a>
## v0.0.296.0

### Panther
- Fixed race condition in semantic analysis of pointers to structs

### PIR
- Added meta `ForwardDeclType`


<!---------------------------------->
<a name="v0.0.295.5"></a>
## v0.0.295.5

### Panther
- Fixed checking of comptime and runtime of intrinsic function calls


<!---------------------------------->
<a name="v0.0.295.4"></a>
## v0.0.295.4

### Panther
- Fixed race condition in semantic analysis of single identifier name resolution within the scope of a union or enum, or within the main scope of a struct


<!---------------------------------->
<a name="v0.0.295.3"></a>
## v0.0.295.3

### Panther
- Fixed semantic analysis of structs when including debug info


<!---------------------------------->
<a name="v0.0.295.2"></a>
## v0.0.295.2

### Panther
- Fixed semantic analysis of instantiation of variadic functions where the variadic param is not a deducer


<!---------------------------------->
<a name="v0.0.295.1"></a>
## v0.0.295.1

### Panther
- Fixed lowering of function with unnamed error return value 


<!---------------------------------->
<a name="v0.0.295.0"></a>
## v0.0.295.0

### Panther
- Added debug info for globals
- Added debug info for try/else statement blocks

### PIR
- Added meta `globalVar`


<!---------------------------------->
<a name="v0.0.294.0"></a>
## v0.0.294.0

### Panther
- Added debug info for block expressions


<!---------------------------------->
<a name="v0.0.293.1"></a>
## v0.0.293.1

### PIR
- Removed lowering of column in source location meta info to improve compatibility


<!---------------------------------->
<a name="v0.0.293.0"></a>
## v0.0.293.0

### Panther
- Added debug info for switch statements
- Fixed deferred execution within a defer block


<!---------------------------------->
<a name="v0.0.292.1"></a>
## v0.0.292.1

### Panther
- Fixed semantic analysis of calling of variadic functions
- Fixed semantic analysis of `for` loop with `#unroll` without an index


<!---------------------------------->
<a name="v0.0.292.0"></a>
## v0.0.292.0

### Panther
- Added debug info for:
	- statement blocks
	- unsafe blocks
	- `while` loops
	- `for` loops
	- `for` loop (not `#unroll`) parameters
- Fixed lowering (to LLVMIR or lower) of for loops

### PIR
- Added source location to `@memcpy`
- Added source location to `@memset`


<!---------------------------------->
<a name="v0.0.291.0"></a>
## v0.0.291.0

### Panther
- Added debug info for if conditionals

### PIR
- Added meta subscope
- Added source location to `@branch`


<!---------------------------------->
<a name="v0.0.290.0"></a>
## v0.0.290.0

### Panther
- Added debug info for unions

### PIR
- Added union metadata 


<!---------------------------------->
<a name="v0.0.289.1"></a>
## v0.0.289.1

### Panther
- Fixed lowering of function that errors and has an unnamed return value


<!---------------------------------->
<a name="v0.0.289.0"></a>
## v0.0.289.0

### Panther
- Added debug info for return parameters
- Added debug info for error parameters (`__ERR`)
- Fixed adding debug info of a function with named error returns
- Fixed lowering copying of return parameter

### PIR
- Fixed lowering when not including debug info


<!---------------------------------->
<a name="v0.0.288.0"></a>
## v0.0.288.0

### Panther
- Added debug info for parameters

### PIR
- Added `@meta.param`
- Added `REFERENCE` and `MUT_REFERENCE` qualifiers to meta qualified types


<!---------------------------------->
<a name="v0.0.287.1"></a>
## v0.0.287.1

### Panther
- Fixed calculating size of non-packed structs

### PIR
- Fixed lowering of metadata of the offsets of struct members
- Fixed calculating size of non-packed structs


<!---------------------------------->
<a name="v0.0.287.0"></a>
## v0.0.287.0

### Panther
- Added debug info to store of variable definition
- Added debug info to assignment
- Fixed lowering of local variables not including debug info

### PIR
- Added meta source location to `@store`


<!---------------------------------->
<a name="v0.0.286.0"></a>
## v0.0.286.0

### PIR
- Renamed `Agent` to `InstrHandler`
- Renamed `ReaderAgent` to `InstrReader`
- Added automatic source locations to`InstrHandler` 


<!---------------------------------->
<a name="v0.0.285.0"></a>
## v0.0.285.0

### Panther
- Added debug info for local variables

### PIR
- Added `@meta.localVar`


<!---------------------------------->
<a name="v0.0.284.1"></a>
## v0.0.284.1

### Panther
- Fixed semantic analysis of type accessor of enums and unions not guaranteeing that name resolution is done when all names are known


<!---------------------------------->
<a name="v0.0.284.0"></a>
## v0.0.284.0
- Fixed multi-processor compile in premake5 build system

### Panther
- Added debug information of enums

### PIR
- Added enum metadata


<!---------------------------------->
<a name="v0.0.283.0"></a>
## v0.0.283.0
- Upgraded build system to premake 5.0.0-beta8


<!---------------------------------->
<a name="v0.0.282.3"></a>
## v0.0.282.3

### Panther
- Fixed calling a function when a parameter requires implicit conversion

### PIR
- Fixed lowering of multiple files
- Fixed lowering of meta types with some dependency orders


<!---------------------------------->
<a name="v0.0.282.2"></a>
## v0.0.282.2
- Minor code changes
	- Renamed all `.h` files to `.hpp`
	- Replaced all `EVO_NODISCARD` with `[[NODISCARD]]` (https://github.com/sublimehq/Packages/pull/4523)


<!---------------------------------->
<a name="v0.0.282.1"></a>
## v0.0.282.1

### Panther
- Fixed lowering of functions that errors without an error value


<!---------------------------------->
<a name="v0.0.282.0"></a>
## v0.0.282.0

### Panther
- Added debug info for arrays

### PIR
- Added array metadata
- Fixed printing of module not including metadata if not module doesn't include all types of metadata


<!---------------------------------->
<a name="v0.0.281.0"></a>
## v0.0.281.0

### Panther
- Added debug info of interface maps
- Fixed adding metadata of structs with no member variables


<!---------------------------------->
<a name="v0.0.280.2"></a>
## v0.0.280.2

### Panther
- Fixed lowering of names of members


<!---------------------------------->
<a name="v0.0.280.1"></a>
## v0.0.280.1

### Panther
- Fixed lowering debug info of `RawPtr`


<!---------------------------------->
<a name="v0.0.280.0"></a>
## v0.0.280.0

### Panther
- Added debug info for array reference types

### PCIT_core
- Added `MapAlloc`


<!---------------------------------->
<a name="v0.0.279.1"></a>
## v0.0.279.1

### Panther
- Fixed optional and pointer qualifiers not being combined properly in some cases


<!---------------------------------->
<a name="v0.0.279.0"></a>
## v0.0.279.0

### Panther
- Added debug info for optional types


<!---------------------------------->
<a name="v0.0.278.0"></a>
## v0.0.278.0

### Panther
- Added debug info to generated `main` and `WinMain`


<!---------------------------------->
<a name="v0.0.277.0"></a>
## v0.0.277.0

### PIR
- Added explicit names to meta


<!---------------------------------->
<a name="v0.0.276.1"></a>
## v0.0.276.1

### Panther
- Fixed lowering metadata of functions with `in` parameters
- Fixed missing metadata on automatic returns


<!---------------------------------->
<a name="v0.0.276.0"></a>
## v0.0.276.0

### PIR
- Removed instructions `@meta.lifetimeStart` and `@meta.lifetimeEnd`


<!---------------------------------->
<a name="v0.0.275.0"></a>
## v0.0.275.0

### PIR
- Added function metadata
	- replaces function dbeug info


<!---------------------------------->
<a name="v0.0.274.0"></a>
## v0.0.274.0

### PIR
- Made lowering to LLVM-IR include function attribute `uwtable` which is required on some targets and fixes some issues with debugging


<!---------------------------------->
<a name="v0.0.273.0"></a>
## v0.0.273.0

### PIR
- Added struct metadata separate from struct type 
	- moved metadata over from struct type to new struct metadata
- Added name to struct metadata


<!---------------------------------->
<a name="v0.0.272.0"></a>
## v0.0.272.0

### Panther
- Added debug source information for labeled return

### PIR
- Added source location to `@jump`


<!---------------------------------->
<a name="v0.0.271.1"></a>
## v0.0.271.1

### Panther
- Fixed incorrectly detecting a circular dependency when accessing struct member types


<!---------------------------------->
<a name="v0.0.271.0"></a>
## v0.0.271.0

### Panther
- Added debug source information for non-labeled return and error statements

### PIR
- Added source location to `@ret`


<!---------------------------------->
<a name="v0.0.270.2"></a>
## v0.0.270.2

### Panther
- Fixed semantic analysis of try/else with unnamed error return value
- Fixed lowering of function with unnamed error return value


<!---------------------------------->
<a name="v0.0.270.1"></a>
## v0.0.270.1

### Panther
- Fixed semantic analysis of try/else


<!---------------------------------->
<a name="v0.0.270.0"></a>
## v0.0.270.0

### Panther
- Added `@buildSetAddDebugInfo()`
- Removed type `BF16`

### PIR
- Added basic type metadata
- Added qualified type metadata
- Added function metadata
- Added struct metadata
- Added source location to `@call`
- Added source location to `@breakpoint`
- Added source location to `@abort`
- Added debug source information for function calls
- Added support for `-` in standard names for types, globals, and functions
- Removed type `BF16`


<!---------------------------------->
<a name="v0.0.269.0"></a>
## v0.0.269.0

### PIR
- Added file metadata


<!---------------------------------->
<a name="v0.0.268.0"></a>
## v0.0.268.0

### PIR
- Added difference between signed and unsigned integer types


<!---------------------------------->
<a name="v0.0.267.1"></a>
## v0.0.267.1

### Panther
- Fixed size calculations for some structs

### PIR
- Fixed alignment calculation for `F80`, `F128`, and integer types larger than `I64`


<!---------------------------------->
<a name="v0.0.267.0"></a>
## v0.0.267.0

### Misc
- Added debug info option C/C++ compilation


<!---------------------------------->
<a name="v0.0.266.0"></a>
## v0.0.266.0

### Panther
- Added function parameter attribute `#mustLabel`


<!---------------------------------->
<a name="v0.0.265.0"></a>
## v0.0.265.0

- Removed "Optimize" and "ReleaseDist" build options. This is intended to only be temporary.

### Misc
- Fixed C/C++ compilation of unnamed struct members
- Fixed C compilation of enums


<!---------------------------------->
<a name="v0.0.264.0"></a>
## v0.0.264.0

- Release builds now work with release build of LLVM
	- See [post on LLVM forums](https://discourse.llvm.org/t/building-a-release-build-created-a-debug-build/89180/11)


<!---------------------------------->
<a name="v0.0.263.0"></a>
## v0.0.263.0

### Panther
- Improved lowering of builtin structs and unions by only doing the lowering if used


<!---------------------------------->
<a name="v0.0.262.0"></a>
## v0.0.262.0

### Panther
- Added support for C/C++ enums
- Fixed C/C++ structs being packed


<!---------------------------------->
<a name="v0.0.261.3"></a>
## v0.0.261.3

### Panther
- Fixed comptime operator `as` of structs


<!---------------------------------->
<a name="v0.0.261.2"></a>
## v0.0.261.2

### Panther
- Fixed comptime implicit conversion


<!---------------------------------->
<a name="v0.0.261.1"></a>
## v0.0.261.1

### PIR
- Fixed `@ugt` in `ExecutionEngine`


<!---------------------------------->
<a name="v0.0.261.0"></a>
## v0.0.261.0

### pthr
- Improved performance of printing PIR to console

### PIR
- Added step execution to `ExecutionEngine` debugger
	- added it to default debugger as a command
- Added showing the line where execution stopped when printing function from stack frame index

### PCIT_core
- Added string color option to `Printer`
- Fixed `Printer::println` when using string mode


<!---------------------------------->
<a name="v0.0.260.0"></a>
## v0.0.260.0

### Panther
- Added automatic running of PIR default debugger when running comptime function

### PIR
- Added debugger support to `ExecutionEngine`
- Added default debugger (`pir::getDefaultDebugger()`)


<!---------------------------------->
<a name="v0.0.259.0"></a>
## v0.0.259.0

### Panther
- Added requirement that `this` of operator `copy` is `read`
- Added requirement that `this` of operator `move` is `mut`
- Fixed functions with some type deducer parameter types
- Fixed default `copy` having `this` as `mut` (should be `read`)


<!---------------------------------->
<a name="v0.0.258.2"></a>
## v0.0.258.2

### Panther
- Fixed array deducers where the array element type is the only deducer


<!---------------------------------->
<a name="v0.0.258.1"></a>
## v0.0.258.1

### Panther
- Fixed stalling in semantic analysis of `@comptimeAssert` when not in global scope


<!---------------------------------->
<a name="v0.0.258.0"></a>
## v0.0.258.0

### Panther
- Changed `@makeInitPtr` to return a mut-qualified pointer
- Fixed designated initializer new members not allowing value `null`
- Fixed adding source directory in build system when not recursive

### Misc
- Updated to [Panther-std v0.0.21.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.21.0)


<!---------------------------------->
<a name="v0.0.257.2"></a>
## v0.0.257.2

### Panther
- Fixed structs being not being allowed to be designated initialized if the compiler automatically generated a default operator `new`


<!---------------------------------->
<a name="v0.0.257.1"></a>
## v0.0.257.1

### Panther
- Fixed semantic analysis of structs with auto-generated special member methods
	- Methods were considered unterminated despite being so
	- Assert fires if any member is an enum
- Fixed struct member variables being required to have comptime values


<!---------------------------------->
<a name="v0.0.257.0"></a>
## v0.0.257.0

### pthr
- Improved AST printing


<!---------------------------------->
<a name="v0.0.256.0"></a>
## v0.0.256.0

### Panther
- Added lowering of PIR names when using readable names to include template parameters in templated functions


<!---------------------------------->
<a name="v0.0.255.0"></a>
## v0.0.255.0

### Panther
- Added function attribute `#rtDiff`
- Added intrinsic `@isComptime`


<!---------------------------------->
<a name="v0.0.254.1"></a>
## v0.0.254.1

### Panther
- Fixed missing check that operator `as` is comptime in comptime scope when implicitly converting


<!---------------------------------->
<a name="v0.0.254.0"></a>
## v0.0.254.0

### Panther
- Removed the concept of interptime
	- Global `const` variables are now comptime, all other interptime values are now runtime
- Added comptime func call values for `@bitCast`
- Fixed `@cttz` not being allowed to be run as a comptime value
- Fixed missing checking that argument of comptime operator `copy` is comptime


<!---------------------------------->
<a name="v0.0.253.1"></a>
## v0.0.253.1

### Panther
- Fixed converting a polymorphic interface reference to a comptime value when the interface has 1 method
- Fixed lowering of creating a polymorphic interface reference when the interface has 1 method


<!---------------------------------->
<a name="v0.0.253.0"></a>
## v0.0.253.0

### Panther
- Added comptime designated initializer `new` union


<!---------------------------------->
<a name="v0.0.252.0"></a>
## v0.0.252.0

### Panther
- Added template parameters with default paramters

### Misc
- Updated to [Panther-std v0.0.20.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.20.0)


<!---------------------------------->
<a name="v0.0.251.1"></a>
## v0.0.251.1

### Panther
- Fixed race condition in lowering functions that use polymorphic interface references
- Fixed polymorphic interface vtables being lowered if there is only 1 method


<!---------------------------------->
<a name="v0.0.251.0"></a>
## v0.0.251.0

### Panther
- Added comptime struct accessor


<!---------------------------------->
<a name="v0.0.250.0"></a>
## v0.0.250.0

### Panther
- Added support for comptime accessors
- Added comptime copy
- Fixed comptime function calls with parameters that are a pointer in the ABI
- Fixed missing checks that return type of comptime func call is trivially deletable


<!---------------------------------->                          
<a name="v0.0.249.1"></a>
## v0.0.249.1

### Panther
- Fixed global variables being allowed to be defined with initializer literals


<!---------------------------------->
<a name="v0.0.249.0"></a>
## v0.0.249.0

### Panther
- Optimized polymorphic interface references when the interface has 1 method
- Fixed lowering of interface method calls duplicating the `this` expression


<!---------------------------------->
<a name="v0.0.248.1"></a>
## v0.0.248.1

### Panther
- Fixed missing check in semantic analysis for terminated array / array reference types with deducers if the element is non-trivially copyable when the terminnator is a deducer


<!---------------------------------->
<a name="v0.0.248.0"></a>
## v0.0.248.0

### Panther
- Changed uninit qualified pointer from `*!` to `*uninit`

### Misc
- Updated to [Panther-std v0.0.19.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.19.0)


<!---------------------------------->
<a name="v0.0.247.0"></a>
## v0.0.247.0

### Panther
- Removed codes from diagnostics


<!---------------------------------->
<a name="v0.0.246.0"></a>
## v0.0.246.0

### Panther
- Added comptime default new
- Changed unions to no longer be default-initializable
- Fixed enums being considered as trivially default-initializable
- Fixed missing checks for comptime `new` being trivially copyable


<!---------------------------------->
<a name="v0.0.245.1"></a>
## v0.0.245.1

### Panther
- Fixed race conditions in semantic analysis when using interfaces in comptime functions
- Fixed lowering of polymorphic interfaces vtables with non-comptime methods


<!---------------------------------->
<a name="v0.0.245.0"></a>
## v0.0.245.0

### Panther
- Added support for returning polymorphic interface references from comptime function calls

### PIR
- Added support for function pointers in `ExecutionEngine`
- Fixed `ExecutionEngine` when using function pointers in globals


<!---------------------------------->
<a name="v0.0.244.0"></a>
## v0.0.244.0

### Panther
- Added support for returning addresses of globals from a comptime function call
- Fixed lowering of `null` auto conversion to optional
- Fixed lowering of setting a global to the address of another global
- Fixed conversion to optional of pointer
- Fixed returning / error returning `null`


<!---------------------------------->
<a name="v0.0.243.0"></a>
## v0.0.243.0

### Panther
- Fixed default initialization of arrays with terminators
- Fixed terminated arrays being considered trivially-default-initializable
- Fixed missing checks that arrays / array references with terminators must have a trivially-copyable element type

### PIR
- Added byte array global values
	- equivalent to array global value in function, however byte array just stores the bytes directly instead of `GlobalValue`


<!---------------------------------->
<a name="v0.0.242.0"></a>
## v0.0.242.0

### Panther
- Added checking for out-of-bounds indexing into arrays and array references when the index is a comptime constant (and the dimension is statically known in array references)


<!---------------------------------->
<a name="v0.0.241.2"></a>
## v0.0.241.2

### Panther
- Fixed missing check for template intrinsic function call without template arguments
- Fixed missing information in diagnostic error for failed to match function overload
- Fixed intrinsic function calls sometimes incorrectly being considered as comptime value


<!---------------------------------->
<a name="v0.0.241.1"></a>
## v0.0.241.1

### Panther
- Fixed type checking of RHS of shift operators


<!---------------------------------->
<a name="v0.0.241.0"></a>
## v0.0.241.0

### Panther
- Added warning "memberTypeByValueAccessor"
- Fixed value accessor being a type


<!---------------------------------->
<a name="v0.0.240.2"></a>
## v0.0.240.2

### Panther
- Fixed semantic analysis incorrectly considering a scope terminated if theres a block expression that has all label terminations in sub-scopes


<!---------------------------------->
<a name="v0.0.240.1"></a>
## v0.0.240.1

### Panther
- Fixed checking of adding files and directories to build


<!---------------------------------->
<a name="v0.0.240.0"></a>
## v0.0.240.0

### Panther
- Added stack traces to running comptime functions when an error occurs
- Added missing checking for iteration of arrays and array references if they're multi-dimensional and terminated 
	- This feature is currently unimplemented

### PIR
- Added stack traces to `ExecutionEngine` when an error occurs


<!---------------------------------->
<a name="v0.0.239.0"></a>
## v0.0.239.0

### Panther
- Fixed lowering of string type globals that aren't explicitly the value of a string literal being lowered as an array instead

### PIR
- Fixed strings always having null-terminator being appended
- Fixed accessing globals in `ExecutionEngine`

### PCIT_core
- Fixed out-of-bounds write in `core::GenericValue(std::string_view)` and `core::GenericValue::fromData()`


<!---------------------------------->
<a name="v0.0.238.0"></a>
## v0.0.238.0

### Panther
- Added attribute `#priv` to symbols that were didn't have it


<!---------------------------------->
<a name="v0.0.237.2"></a>
## v0.0.237.2

### Panther
- Fixed inifinite loop if multiple `@import` had the same path and there was an error


<!---------------------------------->
<a name="v0.0.237.1"></a>
## v0.0.237.1

### Panther
- Fixed race condition in semantic analysis of symbols in a when conditional in a type symbol


<!---------------------------------->
<a name="v0.0.237.0"></a>
## v0.0.237.0

### Panther
- Added intrinsic function `@panic`
- Added builtin `panic`
- Fixed diagnostic for missing builtin symbols
- Fixed diagnostic for redefinition of builtin symbol when definitions are in different files

### Misc
- Updated to [Panther-std v0.0.17.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.17.0)


<!---------------------------------->
<a name="v0.0.236.1"></a>
## v0.0.236.1

### Panther
- Fixed lowering of trivial default initialization
- Fixed lowering of ephemeral values not having operator `delete` being called when they make a method call to a function that isn't a method
- Fixed missing checks for operator `new` statements that are wrapped in parentheses


<!---------------------------------->
<a name="v0.0.236.0"></a>
## v0.0.236.0

### Panther
- Added function attribute `#noReturn`
- Made `@abort` comptime

### PIR
- Added `@callNoReturn`
- Added function attribute `#noReturn`


<!---------------------------------->
<a name="v0.0.235.0"></a>
## v0.0.235.0

### Panther
- Added extra info into the diagnostic errors to explain why a type is not copyable or movable
- Fixed race condition in semantic analysis when explicitly defining operator `copy` 


<!---------------------------------->
<a name="v0.0.234.0"></a>
## v0.0.234.0

### Panther
- Added type traits intrinsic functions:
	- `@isDefaultInitializable`
	- `@isTriviallyDefaultInitializable`
	- `@isComptimeDefaultInitializable`
	- `@isNoErrorDefaultInitializable`
	- `@isSafeDefaultInitializable`
	- `@isTriviallyDeletable`
	- `@isComptimeDeletable`
	- `@isCopyable`
	- `@isTriviallyCopyable`
	- `@isComptimeCopyable`
	- `@isNoErrorCopyable`
	- `@isSafeCopyable`
	- `@isMovable`
	- `@isTriviallyMovable`
	- `@isComptimeMovable`
	- `@isNoErrorMovable`
	- `@isSafeMovable`
	- `@isComparable`
	- `@isTriviallyComparable`
	- `@isComptimeComparable`
	- `@isNoErrorComparable`
	- `@isSafeComparable`
- Fixed stalling in semantic analysis when there are symbols not analyzed due to a when conditional

### Misc
- Updated to [Panther-std v0.0.16.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.16.0)


<!---------------------------------->
<a name="v0.0.233.0"></a>
## v0.0.233.0

### Panther
- Added erroring operator `new`


<!---------------------------------->
<a name="v0.0.232.4"></a>
## v0.0.232.4

### Panther
- Fixed missing unsafe check for untagged union accessors


<!---------------------------------->
<a name="v0.0.232.3"></a>
## v0.0.232.3

### Panther
- Fixed comptime calls of comptime builtin type methods


<!---------------------------------->
<a name="v0.0.232.2"></a>
## v0.0.232.2

### Panther
- Fixed missing checks for comptime for builtin type methods


<!---------------------------------->
<a name="v0.0.232.1"></a>
## v0.0.232.1

### Panther
- Fixed array reference deducers
- Fixed printing of array deducers in diagnostics


<!---------------------------------->
<a name="v0.0.232.0"></a>
## v0.0.232.0

### Panther
- Added `@comptimeError`
- Added `@comptimeAssert`
- Fixed getting comptime global string values
- Fixed printing of array reference type


<!---------------------------------->
<a name="v0.0.231.0"></a>
## v0.0.231.0

### Panther
- Renamed iterable / iterator interfaces to remove the `I` prefix
	- `IIterable` -> `Iterable`
	- `IIterableRT` -> `IterableRT`
	- `IIterableRef` -> `IterableRef`
	- `IIterableRefRT` -> `IterableRefRT`
	- `IIterableMutRef` -> `IterableMutRef`
	- `IIterableMutRefRT` -> `IterableMutRefRT`
	- `IIterator` -> `Iterator`
	- `IIteratorRT` -> `IteratorRT`
	- `IMutIterator` -> `MutIterator`
	- `IMutIteratorRT` -> `MutIteratorRT`

### Misc
- Updated to [Panther-std v0.0.15.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.15.0)


<!---------------------------------->
<a name="v0.0.230.1"></a>
## v0.0.230.1

### PIR
- Fixed JITEngine not targeting the native target


<!---------------------------------->
<a name="v0.0.230.0"></a>
## v0.0.230.0

### Panther
- Added struct attribute `#comptimeAssert`
- Added type checking of the path argument of `@import`, `@importC`, and `@importCpp`


<!---------------------------------->
<a name="v0.0.229.0"></a>
## v0.0.229.0

### Panther
- Made `@pthr.ProjectID` alias distinct
- Moved type alias attributes to after the keyword `alias`
- Moved function alias attributes to after the keyword `alias`

### Misc
- Updated to [Panther-std v0.0.14.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.14.0)


<!---------------------------------->
<a name="v0.0.228.0"></a>
## v0.0.228.0

### Panther
- Renamed "comptime" to "interptime"
- Renamed "constexpr" to "comptime"
- Improved lowering performance
	- Lowered for running comptime functions is saved

### PIR
- Fixed `@sub` not being considered a statement


<!---------------------------------->
<a name="v0.0.227.1"></a>
## v0.0.227.1

### Panther
- Fixed constexpr function calls with default arguments


<!---------------------------------->
<a name="v0.0.227.0"></a>
## v0.0.227.0

### Panther
- Renamed `@importCPP` to `@importCpp`
- Fixed stalling in semantic analysis of recursive constexpr functions

### PIR
- Added max call depth to `ExecutionEngine`

### Misc
- Updated to [Panther-std v0.0.13.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.13.0)


<!---------------------------------->
<a name="v0.0.226.0"></a>
## v0.0.226.0

### Panther
- Added `@atomicRMW`
- Added `@pthr.AtomicRMWOp`
- Fixed instantiation context not showing up in diagnostics if the depth == 1
- Fixed lowering of discarding function return when it's RVO always creating a target pir `@alloca` of type `Ptr`
- Fixed getting location of template function for diagnostics in semantic analysis
- Flxed lowering of indexer on array pointer

### PIR
- Added `@atomicrmw`


<!---------------------------------->
<a name="v0.0.225.1"></a>
## v0.0.225.1

### Panther
- Fixed intrinsic template expression parameters not accepting type aliases properly


<!---------------------------------->
<a name="v0.0.225.0"></a>
## v0.0.225.0

### Panther
- Added `@cmpxchg`
- Fixed value parameter of `@atomicStore` being `read` (correct: `in`)

### PIR
- Added `@cmpxchg`


<!---------------------------------->
<a name="v0.0.224.0"></a>
## v0.0.224.0

### Panther
- Added `@atomicLoad`
- Added `@atomicStore`
- Added `@pthr.AtomicOrdering`
- Fixed parsing of template arguments considering an infix without qualifiers is always a type
- Fixed copy and move type traits of primitives
- Fixed lowering functions with both in and non-in parameters


<!---------------------------------->
<a name="v0.0.223.0"></a>
## v0.0.223.0

### Panther
- Updated semantic analysis to use `pir::ExecutionEngine` for constexpr evaluation instead of `pir::JITEngine`
	- Improves both functionality and performance

### PIR
- Added global variable support to `ExecutionEngine`


<!---------------------------------->
<a name="v0.0.222.0"></a>
## v0.0.222.0

### Panther
- Fixed crashing when lowering a local `def` variable
- Fixed lowering of default initialization of optional pointer
- Fixed race condition in semantic analysis when using `#builtin` symbols
- Fixed `for` for `mut` `IIterable`

### PIR
- Added `ExecutionEngine`
	- missing support for global variables, external functions, function pointers


<!---------------------------------->
<a name="v0.0.221.0"></a>
## v0.0.221.0

### PIR
- Changed lowering to LLVMIR of `fast` calliing convention from `fastcc` to `tailcc`
- Fixed lowering to LLVMIR of calls to functions with `fast` or `cold` calling conventions


<!---------------------------------->
<a name="v0.0.220.3"></a>
## v0.0.220.3

### Panther
- Fixed lowered name of operator `new` initialization containing "assign" if it has parameters


<!---------------------------------->
<a name="v0.0.220.2"></a>
## v0.0.220.2

### Panther
- Fixed signatures of createInterface methods of `@pthr.IIterableRT`, `@pthr.IIterableRefRT`, and `@pthr.IIterableMutRefRT`
	- Fixed to return correct RT version of iterator

### Misc
- Updated to [Panther-std v0.0.12.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.12.0)


<!---------------------------------->
<a name="v0.0.220.1"></a>
## v0.0.220.1

### Panther
- Fixed missing unsafe checks for address-of of uninitialized value


<!---------------------------------->
<a name="v0.0.220.0"></a>
## v0.0.220.0

### Panther
- Added function attribute `#implicit`
- Fixed missing type checking in assignment `new`
- Fixed missing unsafe checking in `forward` (both initialization and assignment)


<!---------------------------------->
<a name="v0.0.219.0"></a>
## v0.0.219.0

### Panther
- Added implicit conversion of array to array reference


<!---------------------------------->
<a name="v0.0.218.4"></a>
## v0.0.218.4

### Panther
- Fixed value state tracking when state is changed within an unsafe block
- Fixed function termination checking at end of statement block

### PIR
- Changed printing of non-standard names to not have yellow for the name string


<!---------------------------------->
<a name="v0.0.218.3"></a>
## v0.0.218.3

### Panther
- Fixed type traits for enums
- Fixed delete, copy, and move type traits for polymorphic interface references
- Fixed checking of valid types for logical and bitwise logical math infix operators


<!---------------------------------->
<a name="v0.0.218.2"></a>
## v0.0.218.2

### Panther
- Fixed type aliases of struct templates


<!---------------------------------->
<a name="v0.0.218.1"></a>
## v0.0.218.1

### Panther
- Fixed crashing or parsing failure when certain invalid statements are used


<!---------------------------------->
<a name="v0.0.218.0"></a>
## v0.0.218.0

### Panther
- Added instantiation context to diagnostic messages
- Fixed missing checks that function parameters are valid when they are instantiated deducers


<!---------------------------------->
<a name="v0.0.217.1"></a>
## v0.0.217.1

### PIR
- Fixed type equivalence checking for array types and function types
	- No longer needs `Module::typesEquivalent` to check equivalence properly


<!---------------------------------->
<a name="v0.0.217.0"></a>
## v0.0.217.0

### Panther
- Added unsafe checking for `@bitCast`
- Changed `@bSwap` to `@byteSwap`
- Added check that shift operator with a fluid LHS and explicitly typed RHS is valid (valid type for LHS)
- Fixed missing checks for intrinsic template arguments
- Fixed lowering `@bitCast`

### PIR
- Added checking that `@bitCast` cast types are primitives
- Changed `@bSwap` to `@byteSwap`
- Changed default calling convesion to fast

### Misc
- Updated to [Panther-std v0.0.11.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.11.0)


<!---------------------------------->
<a name="v0.0.216.0"></a>
## v0.0.216.0

### Panther
- Added `@makeInitPtr`
- Fixed missing checking of arguments in `@isMacroDefined`


<!---------------------------------->
<a name="v0.0.215.1"></a>
## v0.0.215.1

### Panther
- Fixed deduced types and expressions in function parameters being used in function attributes arguments
- Fixed `Byte` not counting as Integral
- Fixed `Bool` values returned from constexpr function calls being true when they should be false

### PIR
- Fixed race condition in debug build (check global name reuse)

### Misc
- Updated to [Panther-std v0.0.10.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.10.0)


<!---------------------------------->
<a name="v0.0.215.0"></a>
## v0.0.215.0

### Panther
- Added `unsafe` blocks
- Added function attribute `#unsafe`
- Added warning "alreadyUnsafe"
- Fixed missing checks for constexpr operator `as` of structs
- Fixed value state determination of method calls
- Fixed missing checks that initialization `copy`/`move` match their assignment counterparts
- Fixed missing checks for constexpr assignment `copy`/`move`
- Fixed race condition in semantic analysis when calling template function

### Misc
- Updated to [Panther-std v0.0.9.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.9.0)


<!---------------------------------->
<a name="v0.0.214.0"></a>
## v0.0.214.0

### PIR
- Added support for non-standard struct names


<!---------------------------------->
<a name="v0.0.213.2"></a>
## v0.0.213.2

### Panther
- Fixed calls to `@import`, `@importC`, and `@importCPP` in explicit types


<!---------------------------------->
<a name="v0.0.213.1"></a>
## v0.0.213.1

### Panther
- Fixed accessor LHS `This`


<!---------------------------------->
<a name="v0.0.213.0"></a>
## v0.0.213.0

### Panther
- Added direct initialization of special member return parameters
- Fixed missing automatic member `delete`s in `delete` overload
- Fixed default `delete` overload calling member `delete` in reverse order


<!---------------------------------->
<a name="v0.0.212.2"></a>
## v0.0.212.2

### Panther
- Fixed default delete of a struct with one or more non-trivially-destructible members always being marked `#rt`


<!---------------------------------->
<a name="v0.0.212.1"></a>
## v0.0.212.1

### Panther
- Fixed crashing in semantic analysis of a struct with a non-trivial member and a default special member


<!---------------------------------->
<a name="v0.0.212.0"></a>
## v0.0.212.0

### Panther
- Fixed lowering of defers at a return in an erroring function
- Fixed auto-deletes
	- sometimes they were in the wrong order
	- sometimes they didn't occur at all
- Fixed crashing when lowering constexpr function with named error return

### PIR
- Added `@meta.lifetimeStart`
- Added `@meta.lifetimeEnd`


<!---------------------------------->
<a name="v0.0.211.1"></a>
## v0.0.211.1

### Panther
- Fixed types definitions within instantiations being considered the same type across all instantiations
- Fixed crashing in semantic analysis of type accessor not in function scope


<!---------------------------------->
<a name="v0.0.211.0"></a>
## v0.0.211.0

### Panther
- Added default new:
	- Arrays
	- Unions
	- Interface Maps
- Fixed `delete` not being called on intermediates
- Fixed `delete` not being called on discards
- Fixed unions being lowered with a tag type sometimes being 1 bit too wide
- Fixed lowering of assignment sometimes causing double deletes
- Fixed `@breakpoint` not being allowed in compile mode
- Fixed new struct assignment calling `delete`


<!---------------------------------->
<a name="v0.0.210.5"></a>
## v0.0.210.5

### Panther
- Fixed "No matching operator [new] overload for this type" diagnostic saying the compiler didn't generate a default operator `new` when the call is not a default `new`


<!---------------------------------->
<a name="v0.0.210.4"></a>
## v0.0.210.4

### Panther
- Fixed type `This` with qualifiers not including the qualifiers properly


<!---------------------------------->
<a name="v0.0.210.3"></a>
## v0.0.210.3

### Panther
- Fixed missing check for valid value stage when using variables with attribute `#global`
- Fixed `var` variables with attribute `#global` sometimes being classified as the wrong value state


<!---------------------------------->
<a name="v0.0.210.2"></a>
## v0.0.210.2

### Panther
- Fixed assignment move not calculating mutablility of argument correctly


<!---------------------------------->
<a name="v0.0.210.1"></a>
## v0.0.210.1

### Panther
- Fixed lowering optional assignemnt copy and move


<!---------------------------------->
<a name="v0.0.210.0"></a>
## v0.0.210.0

### Panther
- Added assignment operator `new` that runs an initializer predicated by a destroy
- Added assignment operator `new` for optional that is not trivially deletable
- Fixed lowering of copy and move in some contexts
- Fixed not properly checking if a type is copyable/movable in a `copy`, `move`, or `forward` for all types
- Fixed not properly checking of value state in a `copy`, `move`, or `forward` for all types
- Fixed implicit conversion assignment
- Fixed lowering of conversion to optional assignment


<!---------------------------------->
<a name="v0.0.209.2"></a>
## v0.0.209.2

### Panther
- Fixed not lowering call to `delete` (implicit or explicit) of optional


<!---------------------------------->
<a name="v0.0.209.1"></a>
## v0.0.209.1

### Panther
- Fixed missing check for `#priv` of global member variables


<!---------------------------------->
<a name="v0.0.209.0"></a>
## v0.0.209.0

### Panther
- Added `switch` statements
- Fixed crashing when lowering designated initializer new tagged union in some cases

### PIR
- Adjusted printing of modules
	- switch cases now are on individual lines
	- function arameters are on their own lines if the function has more than 1 parameter
- Fixed `@abort` when lowered to LLVMIR


<!---------------------------------->
<a name="v0.0.208.3"></a>
## v0.0.208.3

### Panther
- Fixed printing of polymorphic interface references in diagnostics


<!---------------------------------->
<a name="v0.0.208.2"></a>
## v0.0.208.2

### Panther
- Fixed interface impl method matching not working properly if it has no `this` parameter
- Fixed unexpected behavior (such as hitting crashing) when an error in parsing the type of the error return value errored
- Fixed missing checks of using a deducer return type for a interface method declaration with a default implementation


<!---------------------------------->
<a name="v0.0.208.1"></a>
## v0.0.208.1

### Panther
- Fixed missing checks of methods in an interface impl of an interface with no methods


<!---------------------------------->
<a name="v0.0.208.0"></a>
## v0.0.208.0

### Panther
- Added variadic function parameters
- Added attribute `#unroll` for `for` loops with variadic function parameters
- Added error that `F128` is unimplemented
- Added warning `@built.PackageWarningSettings.experimentalF80`
	- "Type `F80` is experimental, and may not work as expected"
- Fixed value state checking for function parameters
- Fixed `for` params with explicit `read`
- Fixed value state tracking failing when a value state was changed in a sub-scope which also contained an `if` statement (after the value state change)


<!---------------------------------->
<a name="v0.0.207.1"></a>
## v0.0.207.1

### Panther
- Fixed lowering of for loop with more than 1 iterable


<!---------------------------------->
<a name="v0.0.207.0"></a>
## v0.0.207.0

### Panther
- Added new array reference syntax
	- `[Int:3,*mut]` -> `[Int:*mut(3,*)]`
	- Allows for 1-dimensional arrays references with known size
- Added checking of known dimensions of array reference in `Array as ArrayReference` 
- Fixed initalization of array references with known dimensions (output from semantic analysis was incorrect)


<!---------------------------------->
<a name="v0.0.206.0"></a>
## v0.0.206.0

### Panther
- Added `in` `this` parameters
- Added checking for mutability of operator `copy` overloads


<!---------------------------------->
<a name="v0.0.205.0"></a>
## v0.0.205.0

### Panther
- Added checking that implicit conversion to optional is done with an ephemeral value


<!---------------------------------->
<a name="v0.0.204.1"></a>
## v0.0.204.1

### Panther
- Fixed incorrect assert in parsing optional type


<!---------------------------------->
<a name="v0.0.204.0"></a>
## v0.0.204.0

### Panther
- Added member variable attribute `#priv`
- Added checking for invalid use of non-local variable attribute `#pub`


<!---------------------------------->
<a name="v0.0.203.0"></a>
## v0.0.203.0

### Panther
- Added function aliases
- Added keyword `alias`
- Modified type aliases be `type {IDENTIFIER} = alias {TYPE};`
- Removed special import names "build" and "math"

### Misc
- Updated to [Panther-std v0.0.8.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.8.0)


<!---------------------------------->
<a name="v0.0.202.0"></a>
## v0.0.202.0

### Panther
- Added alias attribute `#distinct`
- Modified aliases to be `type {IDENTIFIER} = {TYPE};`
- Removed keyword `alias`
- Fixed assignment `new`, `copy`, `move`, and `forward` being generated incorrectly

### Misc
- Updated to [Panther-std v0.0.7.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.7.0)


<!---------------------------------->
<a name="v0.0.201.0"></a>
## v0.0.201.0

### Panther
- Moved `@pthr.PackageID` and `@pthr.PackageWarningSettings` to `@build`
- Modified function types to no longer include return parameter name and error parameter name


<!---------------------------------->
<a name="v0.0.200.0"></a>
## v0.0.200.0

### Panther
- Renamed "Project" to "Package"
- Added package names
- Added diagnostic printing of types to include the parent symbol and package name
- Added lowering of PIR names when using readable names to include parent symbol and package name
- Fixed some builtin interfaces:
	- `IIterableRT`
	- `IIterableRefRT`
	- `IIterableMutRefRT`


<!---------------------------------->
<a name="v0.0.199.1"></a>
## v0.0.199.1

### Panther
- Fixed race condition in semantic analysis when using builtin symbols


<!---------------------------------->
<a name="v0.0.199.0"></a>
## v0.0.199.0

### Panther
- Added interface maps
	- replaces polymorphic inteface references
	- replaces interface deducers
- Changed names of builtin interfaces to add prefix "I"
- Fixed checking of operator `as` from a pointer to a pointer not working properly
- Fixed operator `as` of LHS structs not working with alias
- Fixed operator `as` of Array to Array Reference not working with alias elements

### Misc
- Updated to [Panther-std v0.0.6.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.6.0)


<!---------------------------------->
<a name="v0.0.198.0"></a>
## v0.0.198.0

### Panther
- Added decaying of type aliases when used as a struct template argument
- Fixed `@arrayElementTypeID()` and `@arrayRefElementTypeID()` when using aliases

### Misc
- Updated to [Panther-std v0.0.5.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.5.0)


<!---------------------------------->
<a name="v0.0.197.1"></a>
## v0.0.197.1

### Panther
- Fixed crashing when getting location of a block expression output in some contexts


<!---------------------------------->
<a name="v0.0.197.0"></a>
## v0.0.197.0

### Panther
- Added `@buildAddSourceDirectory()`
- Added `@buildSetStdLibProject()`
- Removed `@buildSetUseStdLib()`
- Fixed various issues with adding files and directories


<!---------------------------------->
<a name="v0.0.196.0"></a>
## v0.0.196.0

### Panther
- Added interface impl attributes
- Added interface impl `#builtin` for the following:
	- `array.Iterable`
	- `array.IterableRT`
	- `arrayRef.IterableRef`
	- `arrayRef.IterableRefRT`
	- `arrayMutRef.IterableMutRef`
	- `arrayMutRef.IterableMutRefRT`
- Changed iterable model to `Iterable` and `MutIterable` to `Iterable`, `IterableRef`, and `IterableMutRef`
- Fixed instantiating a deducer impl in another file
- Fixed Array Reference `.data()` returning a const or mut pointer based on if the array reference value was mutable, not the type
- Fixed type checking of `for` loop iterable value not working properly with type aliases


<!---------------------------------->
<a name="v0.0.195.2"></a>
## v0.0.195.2

### Panther
- Fixed unexpected behavior (such as crashing) when instantiating a deducer impl more than once


<!---------------------------------->
<a name="v0.0.195.1"></a>
## v0.0.195.1

### Panther
- Fixed  `This` not being allowed inside a deducer interface impl


<!---------------------------------->
<a name="v0.0.195.0"></a>
## v0.0.195.0

### Panther
- Added support for `This` inside an interface impl


<!---------------------------------->
<a name="v0.0.194.0"></a>
## v0.0.194.0

### Panther
- Added function attribute `#builtin()`
- Fixed race condition in semantic analysis of `as` from a struct
- Fixed deducer impl not working with array / array reference types


<!---------------------------------->
<a name="v0.0.193.4"></a>
## v0.0.193.4

### Panther
- Fixed race condition when using aliases


<!---------------------------------->
<a name="v0.0.193.3"></a>
## v0.0.193.3

### Panther
- Fixed lowering of array reference `.data()` in some contexts


<!---------------------------------->
<a name="v0.0.193.2"></a>
## v0.0.193.2

### Panther
- Fixed type comparasion of aliases with qualifiers or arrays / array references
- Fixed semantic analysis disallowing indexer of pointer to array reference
- Fixed race condition in semantic analysis when return parameters are aliases

### Misc
- Updated to [Evo v1.39.0](https://github.com/12Thanjo/Evo/blob/main/CHANGELOG.md#v1.39.0)


<!---------------------------------->
<a name="v0.0.193.1"></a>
## v0.0.193.1

### Panther
- Fixed crashing when defining a function using a polymorphic interface deducer parameter


<!---------------------------------->
<a name="v0.0.193.0"></a>
## v0.0.193.0

### Panther
- Added `@arrayElementTypeID` and `@arrayRefElementTypeID`


<!---------------------------------->
<a name="v0.0.192.1"></a>
## v0.0.192.1

### Panther
- Fixed missing checking for `#pub` for functions and struct templates
- Fixed crashing or incorrect behavior when instantiating a struct template that's in another file


<!---------------------------------->
<a name="v0.0.192.0"></a>
## v0.0.192.0

### Panther
- Added `INCLUDE_PADDING` template parameter to `@numBytes` and `@numBits` 
- Fixed crashing or incorrect behavior when instantiating a template that's in another file


<!---------------------------------->
<a name="v0.0.191.1"></a>
## v0.0.191.1

### Panther
- Fixed lowering of `for` loop adding uncessesary calls to `iterator.next()` and incrementing the index on `break`, `return`, and `error`
- Fixed `errorDefer` running on `break` and `continue`


<!---------------------------------->
<a name="v0.0.191.0"></a>
## v0.0.191.0

### Panther
- Added builtin-type methods
	- Array `.data()`
	- Array reference `.data()`


<!---------------------------------->
<a name="v0.0.190.0"></a>
## v0.0.190.0

### Panther
- Added `for` loops
- Changed names of some builtin interfaces
	- `@pthr.RTIterable` -> `@pthr.IterableRT`
	- `@pthr.RTIterator` -> `@pthr.IteratorRT`
	- `@pthr.MutRTIterable` -> `@pthr.MutIterableRT`
	- `@pthr.MutRTIterator` -> `@pthr.MutIteratorRT`

### Misc
- Updated to [Evo v1.37.0](https://github.com/12Thanjo/Evo/blob/main/CHANGELOG.md#v1.37.0)


<!---------------------------------->
<a name="v0.0.189.0"></a>
## v0.0.189.0

### Panther
- Added deducer interface impls


<!---------------------------------->
<a name="v0.0.188.5"></a>
## v0.0.188.5

### Panther
- Fixed type deducers and interface deducers in the same type


<!---------------------------------->
<a name="v0.0.188.4"></a>
## v0.0.188.4

### Panther
- Fixed method calls on interfaces deducers only working properly if the method has the same name
- Fixed interface deducers with qualifiers
- Fixed interface deducer method call when doing automatic dereference
- Fixed crashing when there is a parsing error in an interface impl


<!---------------------------------->
<a name="v0.0.188.3"></a>
## v0.0.188.3

### Panther
- Fixed missing checks for interface impl redeclaration


<!---------------------------------->
<a name="v0.0.188.2"></a>
## v0.0.188.2

### Panther
- Fixed race condition in semantic analysis


<!---------------------------------->
<a name="v0.0.188.1"></a>
## v0.0.188.1

### Panther
- Fixed missing checking for block expression return parameter being a non-polymorphic interface deducer


<!---------------------------------->
<a name="v0.0.188.0"></a>
## v0.0.188.0

### Panther
- Added non-polymorphic interface deducers for variables
- Fixed non-polymorphic interface deducers that have the interface as a struct parameter
- Fixed checking that variables that cannot be defined without explicit types also doesn't have a deducer type


<!---------------------------------->
<a name="v0.0.187.0"></a>
## v0.0.187.0

### Panther
- Added interface impl within the definition of an interface

### pthr
- Fixed various formatting issues when printing the AST


<!---------------------------------->
<a name="v0.0.186.1"></a>
## v0.0.186.1

### Panther
- Fixed shadowing checks for member variables and methods


<!---------------------------------->
<a name="v0.0.186.0"></a>
## v0.0.186.0

### Panther
- Added builtin iterating interfaces:
	- `@pthr.Iterable` and `@pthr.Iterator`
	- `@pthr.MutIterable` and `@pthr.MutIterator`
	- `@pthr.RTIterable` and `@pthr.RTIterator`
	- `@pthr.MutRTIterable` and `@pthr.MutRTIterator`
- Fixed automatic dereference of struct methods and indexers not properly considering if the pointer is `mut` or not
- Fixed interface impl inline-defined function definitions being added to namespace


<!---------------------------------->
<a name="v0.0.185.0"></a>
## v0.0.185.0

### Panther
- Added interface impl inline-defined function definition


<!---------------------------------->
<a name="v0.0.184.2"></a>
## v0.0.184.2

### Panther
- Fixed template type parameter not including qualifiers in some cases


<!---------------------------------->
<a name="v0.0.184.1"></a>
## v0.0.184.1

### Panther
- Fixed race condition in semantic analysis when instantiating a template function


<!---------------------------------->
<a name="v0.0.184.0"></a>
## v0.0.184.0

### Panther
- Added support for matching interfaces for non-polymorphic interface method return values for more types
	- Types with any qualifiers
	- Arrays
	- Array references
- Fixed ephemeral values not properly being considered as mutable
- Fixed instantiation of a function with a interface inline-template parameter failing due to semantic analysis attempting to extract deducers


<!---------------------------------->
<a name="v0.0.183.0"></a>
## v0.0.183.0

### Panther
- Added polymorphic interface references
	- Replaces interface pointers
- Added checking in semantic analysis that base type is valid


<!---------------------------------->
<a name="v0.0.182.0"></a>
## v0.0.182.0

### Panther
- Added interface return types for non-polymorphic interfaces
- Added checking for interface return and error return types
- Fixed crashing when declaring an interface impl of a method that returns void
- Fixed race condition in expression `as` interface pointer


<!---------------------------------->
<a name="v0.0.181.2"></a>
## v0.0.181.2

### Panther
- Fixed stall when there's a local function inside a function that is templated entirely based on an interface parameter


<!---------------------------------->
<a name="v0.0.181.1"></a>
## v0.0.181.1

### Panther
- Fixed race condition in circular dependency detection


<!---------------------------------->
<a name="v0.0.181.0"></a>
## v0.0.181.0

### Panther
- Changed mutable pointer being `*` and read-only pointer being `*|` to `*mut` and `*` respectively
- Removed read-only address of operator (prefix `&|`)


<!---------------------------------->
<a name="v0.0.180.2"></a>
## v0.0.180.2

### Panther
- Fixed constexpr checking of `delete`, `copy`, and `move` 
- Fixed race condition of lowering function that calls constexpr assignment `copy` or assignment `move`, `forward`, and assignment `forward`


<!---------------------------------->
<a name="v0.0.180.1"></a>
## v0.0.180.1

### Panther
- Fixed `in` parameters being considered as const


<!---------------------------------->
<a name="v0.0.180.0"></a>
## v0.0.180.0

### Panther
- Added polymorphic/non-polymorphic interfaces
- Fixed crashing when calling an interface method statement
- Fixed crashing or incorrect lowering when lowering use of return parameters
- Fixed interface pointer accessors not computing mutability properly


<!---------------------------------->
<a name="v0.0.179.1"></a>
## v0.0.179.1

### Panther
- Fixed crashing when calling an indexer on a struct that has no indexer overload
- Fixed qualifiers on a struct indexer call not being checked
- Fixed operator `new` in a constexpr function not being checked if it is constexpr
- Fixed readable name mangling of indexer overloads


<!---------------------------------->
<a name="v0.0.179.0"></a>
## v0.0.179.0

### Panther
- Added overloading of indexer
- Fixed function overload resolution error diagnostic for incorrect number of arguments being off by 1 if call is a method


<!---------------------------------->
<a name="v0.0.178.0"></a>
## v0.0.178.0

### Panther
- Added overloading of prefix `-`, `~`, and `!`


<!---------------------------------->
<a name="v0.0.177.0"></a>
## v0.0.177.0

### Panther
- Added try/else expressions for interface calls


<!---------------------------------->
<a name="v0.0.176.0"></a>
## v0.0.176.0

### Panther
- Added try/else statements for interface calls


<!---------------------------------->
<a name="v0.0.175.2"></a>
## v0.0.175.2

### Panther
- Fixed stalling when has interface impl that has a runtime function
- Fixed constexpr lowering of interface impl when a function isn't constexpr

### PIR
- Fixed nullptr not counting as a constant


<!---------------------------------->
<a name="v0.0.175.1"></a>
## v0.0.175.1

### Panther
- Fixed crashing when printing of AST of try/else statements


<!---------------------------------->
<a name="v0.0.175.0"></a>
## v0.0.175.0

### Panther
- Added try/else statements


<!---------------------------------->
<a name="v0.0.174.1"></a>
## v0.0.174.1

### Panther
- Fixed crashing when constexpr lowering of functions that error without error parameters and have non-named non-implicit-rvo returns


<!---------------------------------->
<a name="v0.0.174.0"></a>
## v0.0.174.0

### Panther
- Added `==` and `!=` for optional, array, array reference, and union
- Fixed implicit conversion checking for fluid integrals to optional of integrals incorrectly saying some values required truncation
- Fixed incorrectly erroring for `<`, `<=`, `>`, and `>=` of primitive types


<!---------------------------------->
<a name="v0.0.173.2"></a>
## v0.0.173.2

### Panther
- Fixed crashing when doing an unimplemented comparative infix operator
- Fixed crashing when calling a function with aggregate template parameters


<!---------------------------------->
<a name="v0.0.173.1"></a>
## v0.0.173.1

### Panther
- Fixed not checking for defining `copy`and `move` for where it was explicitly deleted


<!---------------------------------->
<a name="v0.0.173.0"></a>
## v0.0.173.0

### Panther
- Added composite assignment for builtin types


<!---------------------------------->
<a name="v0.0.172.2"></a>
## v0.0.172.2

### Panther
- Fixed lowering of shift-right expressions having `#exact` being inverted


<!---------------------------------->
<a name="v0.0.172.1"></a>
## v0.0.172.1

### Panther
- Fixed lowering of chained logical and / logical or operations


<!---------------------------------->
<a name="v0.0.172.0"></a>
## v0.0.172.0

### Panther
- Added infix operator overloading
- Added composite assignment operator overloading
- Fixed race condition sometimes causing crashing when errors in semantic analysis occurred

### PCIT_core
- `SpinLock` moved into Evo


<!---------------------------------->
<a name="v0.0.171.0"></a>
## v0.0.171.0

### Panther
- Added deducers to templates
- Fixed template parameters based on deducers in an array type or array reference type not working properly


<!---------------------------------->
<a name="v0.0.170.5"></a>
## v0.0.170.5

### Panther
- Fixed crashing when getting declaration of template


<!---------------------------------->
<a name="v0.0.170.4"></a>
## v0.0.170.4

### Panther
- Fixed automatic creation of operator `new` if the default initialization required default arguments


<!---------------------------------->
<a name="v0.0.170.3"></a>
## v0.0.170.3

### Panther
- Fixed arrays with terminator returned from constexpr function calls not including the terminator


<!---------------------------------->
<a name="v0.0.170.2"></a>
## v0.0.170.2

### Panther 
- Fixed passing fluid value to parameter that's template
- Fixed diagnostic error for "no function overload found" not showing template overloads if declaration creation failed when both template and non-template functions are part of the overload set
- Fixed various overload failing diagnostic messages giving incorrect or not enough information
- Fixed stall being detected incorrectly when template declarations are instantiations but not the definition


<!---------------------------------->
<a name="v0.0.170.1"></a>
## v0.0.170.1

### Panther
- Fixed diagnostic error for "no function overload found" not showing all overloads when both template and non-template functions are part of the overload set


<!---------------------------------->
<a name="v0.0.170.0"></a>
## v0.0.170.0

### Panther
- Added expression deducers
- Added type checking of array terminators / array reference terminators
- Fixed constexpr function call if it is implicit RVO
- Fixed implicit RVO checking not taking into account if a type is trivially movable
- Fixed lowering of arrays with terminators
- Fixed getting size of arrays with terminators where the size of the element is 1 byte


<!---------------------------------->
<a name="v0.0.169.2"></a>
## v0.0.169.2

### Panther
- Fixed lowering of function calls to C/C++ functions with arguments
- Fixed compilation errors when compiling some lib-C headers
- Fixed crashing when compiling some lib-C headers


<!---------------------------------->
<a name="v0.0.169.1"></a>
## v0.0.169.1

### Panther
- Fixed calculation of numBits and numBytes of primitive types without padding
	- By extension fixes any issues caused by it, such as checking if a fluid integral would need to be truncated


<!---------------------------------->
<a name="v0.0.169.0"></a>
## v0.0.169.0

### Panther
- Added enums
- Added checking if expression is in function scope (also fixes crashing when doing so):
	- operator `copy`
	- operator `move`
	- operator `forward`
	- `this`
- Fixed printing of AST for Union member statements
- Fixed error diagnostic for when a fluid integer is negative is the target type is unsigned
- Fixed crashing when using global `const` variable outside of function scope


<!---------------------------------->
<a name="v0.0.168.1"></a>
## v0.0.168.1

### Panther
- Minor code refactors


<!---------------------------------->
<a name="v0.0.168.0"></a>
## v0.0.168.0

### Panther
- Added tagged unions
	- Added comparison of the tag
- Fixed ouptut parameter of constructors of types with no members not counting as initialized

### PIR
- Added `@switch`


<!---------------------------------->
<a name="v0.0.167.0"></a>
## v0.0.167.0

### Panther
- Added support for interface methods with `this` parameters
- Fixed interfaces not being considered type scope in semantic analysis

### pthr
- Improved messaging of invalid paths for files/projects 
- Fixed project ids being incorrect for compilation source files when adding the Panther standard library


<!---------------------------------->
<a name="v0.0.166.1"></a>
## v0.0.166.1

### Panther
- Fixed method calls on template instantiation on interfaces only working properly if the method has the same name


<!---------------------------------->
<a name="v0.0.166.0"></a>
## v0.0.166.0

### Panther
- Added checking that all return parameters are initialized at a `return` statement
	- same with error returns
- Added warning for `delete` statement of moved-from expression
- Added warning for `delete` statement of a trivially-deletable type
- Improved diagnostic message for why an argument of a `delete` statement is invalid
- Fixed diagnostic locations for builtin symbols
- Fixed initialization checks is some cases for:
	- return parameters
	- error exception parameters
	- block expression return parameters
- Fixed constexpr lowering of functions with error return values


<!---------------------------------->
<a name="v0.0.165.0"></a>
## v0.0.165.0

### Panther
- Added implicit RVO


<!---------------------------------->
<a name="v0.0.164.0"></a>
## v0.0.164.0

### Panther
- Added optional `.extract()`
- Fixed lowering of operators `copy` and `move` sometimes being incorrect for trivial types


<!---------------------------------->
<a name="v0.0.163.0"></a>
## v0.0.163.0

### Panther
- Added operator overloading `copy` and `move`
- Added checking that all members of the output of operator `new` are initialized
- Added missing deletion of the LHS of assignment
- Fixed not deleting in default `new` assignment operator


<!---------------------------------->
<a name="v0.0.162.0"></a>
## v0.0.162.0

### Panther
- Added automatic creation of operator `delete`
- Added checking that block expressions declare their return parameters
	- Fixes crashing if they aren't declared
- Fixed automatic calling of deleters not happening at `break` and `continue` statements
- Fixed defers and automatic calling of deleters not happening at the right time in block scopes
- Fixed value state tracking hoisting declarations into parent scopes
- Fixed crashing when lowering a discarding assignment of a fluid value


<!---------------------------------->
<a name="v0.0.161.1"></a>
## v0.0.161.1

### Panther
- Fixed race condition for compiler-constructed constexpr default operator `new`


<!---------------------------------->
<a name="v0.0.161.0"></a>
## v0.0.161.0

### Panther
- Added `delete` statement
- Fixed missing automatic deletion of members in operator `delete`
- Fixed trivially-default-initable detection not taking default member values into account
- Fixed lowering of `defer` and `deleters` in functions that return `Void` that have an implicit `return`
- Fixed automatic deleters sometimes being run in the wrong order


<!---------------------------------->
<a name="v0.0.160.0"></a>
## v0.0.160.0

### Panther
- Added overloading operator `delete`
- Added compiler created default operator `new` using default values


<!---------------------------------->
<a name="v0.0.159.0"></a>
## v0.0.159.0

### Panther
- Added compiler default generated operator `new`
- Added operator `new` for primitives
- Fixed missing checks that arguments to operator `new` for optional and array reference are ephemeral
- Fixed comptime calling of operator `new`


<!---------------------------------->
<a name="v0.0.158.0"></a>
## v0.0.158.0

### Panther
- Added operator `new` of optionals
- Added operator `new` of array references
- Added checking of operator `as` to array reference if it not being read-only is valid
- Fixed crashing and/or incorrect behavior when instantiating template functions that are defined in a different file
- Fixed assert firing in debug mode when dynamically importing files
- Fixed crashing when getting size of an optional
- Fixed crashing when calling methods on builtin type

### pthr
- Fixed printing of AST of functions that are operator overloads


<!---------------------------------->
<a name="v0.0.157.0"></a>
## v0.0.157.0

### Panther
- Added overloading operator `new`
- Added checking for function parameters that are uninitialized pointers
- Fixed member vars incorrectly erroring as shadowed
- Fixed return parameters and error return parameters not being uninitialized
- Fixed lowering of methods with parameters


<!---------------------------------->
<a name="v0.0.156.0"></a>
## v0.0.156.0

### Panther
- Added logical infix operators (`&&`, `||`)
- Added support for lowering builtin types only if they are used

### PIR
- Added `@phi` instruction


<!---------------------------------->
<a name="v0.0.155.1"></a>
## v0.0.155.1

### Panther
- Fixed bitwise logical operators (`&`, `|`, `^`) for `Bool`


<!---------------------------------->
<a name="v0.0.155.0"></a>
## v0.0.155.0

### Panther
- Added support for macros with values
	- integer values
	- float values
	- bool values
	- identifier values
	- parenthesis enclosed values
	- brace enclosed values
- Fixed condition in when conditional not being properly classified as constexpr (which could in some cases cause crashes)
- Fixed constexpr infix math operators for `Bool`
- Fixed constexpr operator `as` for `Bool`
- Fixed constexpr infix math operators not maintaining correct types


<!---------------------------------->
<a name="v0.0.154.1"></a>
## v0.0.154.1

### Panther
- Fixed race condition when using type `This`


<!---------------------------------->
<a name="v0.0.154.0"></a>
## v0.0.154.0

### Panther
- Added build system intrinsic functions
	- `@buildCreateProject`
	- `@buildAddSourceFile`
	- `@buildAddCHeaderFile`
	- `@buildAddCPPHeaderFile`
- Added `@pthr`
	- Added `@pthr.ProjectWarningSettings`
- Added parsing of accessors on intrinsics
- Fixed intrinsics incorrectly being allowed in comptime
	- `@abort`
	- `@breakpoint`
	- `@builtSetNumThreads`
	- `@buildSetOutput`
	- `@buildSetUseStdLib`


<!---------------------------------->
<a name="v0.0.153.0"></a>
## v0.0.153.0

### Panther
- Added builtin-type methods
	- Array `.size()`
	- Array `.dimensions()`
	- Array reference `.size()`
	- Array reference `.dimensions()`
- Fixed crashing when doing some invalid `as` conversions


<!---------------------------------->
<a name="v0.0.152.1"></a>
## v0.0.152.1

### Panther
- Fixed crashing when printing Char expressions


<!---------------------------------->
<a name="v0.0.152.0"></a>
## v0.0.152.0

### Panther
- Added uninitialized pointers
- Added array references
- Fixed printing of array types having an extra comma
- Fixed crashing when there are too few indices in an indexer
- Fixed PIR lowering of multi-dimensional arrays having the dimensions in the wrong order


<!---------------------------------->
<a name="v0.0.151.0"></a>
## v0.0.151.0

### Panther
- Added importing C/C++ function definitions
- Added importing C/C++ global variables
- Added support for mangled functions


<!---------------------------------->
<a name="v0.0.150.0"></a>
## v0.0.150.0

### Panther
- Added checking for usage of uninitialized and moved-from values
- Added union designated initializer operator new


<!---------------------------------->
<a name="v0.0.149.1"></a>
## v0.0.149.1

### Panther
- Fixed array initializer new with aliases
- Fixed array indexers when the type is an alias

### PIR
- Fixed first indentation level being 3 spaces instead of 4


<!---------------------------------->
<a name="v0.0.149.0"></a>
## v0.0.149.0

### Panther
- Added support for constexpr functions returning:
	- arrays
	- alias
	- union
- Added support for constexpr functions with parameters of type:
	- struct
	- array
	- union
- Improved performance of running a constexpr function at compile-time
- Fixed race condition in semantic analysis when using a struct
- Fixed code generation of copying a reference parameter always copying the size of a pointer
- Fixed decision if a read parameter should be a copy not waiting for the definition of the parameter type


<!---------------------------------->
<a name="v0.0.148.0"></a>
## v0.0.148.0

### Panther
- Added importing of C/C++ macros definitions
- Added `@isMacroDefined()`
- Added type `CWChar`
- Updated LibC
	- Fixes errors when including `immintrin.h`
- Improved binary size by not linking against unused LLVM libs
	- Fixed build warning
- Removed `core::IterRange`
	- (now part of Evo, so using that version)
- Fixed optimized builds failing due to being too large
- Fixed name mangling of C/C++ union types
- Fixed various crashes when importing C/C++ code


<!---------------------------------->
<a name="v0.0.147.1"></a>
## v0.0.147.1

### Panther
- Added missing error diagnostics for failing to instantiate functions
- Fixed crashing when failing to deduce an parameter type for function template instantiation
- Fixed templated methods
- Fixed `@getNumBytes()` and `@getNumBits()` giving the wrong value for empty types


<!---------------------------------->
<a name="v0.0.147.0"></a>
## v0.0.147.0

### Panther
- Added importing C function declarations
- Fixed `@getNumBytes` giving the wrong value for some widths of arbitrary bit-width integers
- Fixed C compilation 
	- of types with attributes
	- of types within parentheses
	- of function types
	- include paths for Linux
	- unnamed types
	- types like `const char*` being imported as `Char*?` instead of `Char*|?`

### Misc
- Added missing files needed for libc


<!---------------------------------->
<a name="v0.0.146.0"></a>
## v0.0.146.0

### Panther
- Added support for importing C unions
- Added support for importing C structs


<!---------------------------------->
<a name="v0.0.145.0"></a>
## v0.0.145.0

### Panther
- Added diagnostic reasons for failing to match template function overload
- Added checking for too many function template arguments
- Fixed template methods expecting the `this` parameter as an argument


<!---------------------------------->
<a name="v0.0.144.0"></a>
## v0.0.144.0

### Panther
- Added untagged unions
- Added checking that the type of argument of operator `copy` is copyable
- Added checking that the type of argument of operator `move` is movable
- Improved memory usage of Semantic Analysis
- Fixed printing of AST for struct (no arrow to attribute block minor-header)
- Fixed template type parameter declaration being `type` when it should be `Type`


<!---------------------------------->
<a name="v0.0.143.1"></a>
## v0.0.143.1

### Panther
- Fixed semantic analysis of automatic dereferencing accessor being considered ephemeral when it should have been concrete
- Fixed implicit conversion of fluid values to optionals


<!---------------------------------->
<a name="v0.0.143.0"></a>
## v0.0.143.0

### Panther
- Added type `This`
- Changed TypeID converter from `Type(...{EXPR}...)` to `type(...{EXPR}...)`

### Misc
- Removed build mode "Debug"
- Renamed build mode "Dev" to "Debug"


<!---------------------------------->
<a name="v0.0.142.1"></a>
## v0.0.142.1

### Panther
- Fixed crashing when compiling C/C++ code
- Fixed crashing in default diagnostic callback for Clang errors that point to after the code line

### Misc
- Updated LibC
	- Also fixes warnings from Clang such as when compiling `stdio.h`


<!---------------------------------->
<a name="v0.0.142.0"></a>
## v0.0.142.0

### Panther
- Added optional types
- Added null checking of optional types
- Added optional unwrapping
- Added specific error diagnostic when moving an in-parameter
- Fixed constexpr functions with in-parameters
- Fixed calls to functions with in-parameters sometimes not calling the correct version of the target function
- Fixed PIR lowering of indexers in certain cases (such as assignment)

### PIR
- Fixed `Agent` incorrectly asserting that `@ieq` cannot compare pointers
- Fixed `Agent` incorrectly asserting that `@ineq` cannot compare `Bool`s


<!---------------------------------->
<a name="v0.0.141.0"></a>
## v0.0.141.0

### Panther
- Added array initializer operator `new`
- Added function call statements with template parameter pack
- Fixed parsing of array types as template parameters
- Fixed type deducers in array types
- Fixed calls to a function with a type deducer parameter incorrectly failing to match overload in some cases


<!---------------------------------->
<a name="v0.0.140.0"></a>
## v0.0.140.0

### Panther
- Added compiling of C and C++ headers
	- `typedef` and `using` alias
	- types `void`, primitives, pointers, lvalue/rvalue references
	- libc
- Added `@importC` and `@importCPP`
- Renamed "Platform" to "Target", (and "OS" to "Platform")
- Renamed "Typedef" to "Distinct Alias"

### Misc
- Added LibC 
	- [Huge thanks to Zig!](https://github.com/ziglang/zig/tree/master/lib/libc)


<!---------------------------------->
<a name="v0.0.139.0"></a>
## v0.0.139.0

### Panther
- Added indexers (`[]`)


<!---------------------------------->
<a name="v0.0.138.0"></a>
## v0.0.138.0

### Panther
- Added array types
- Added string template args
- Fixed lowering to PIR of string values
- Fixed string literals being given a type of array (corrected to a read-only pointer to an array)
- Fixed type deducers incorrectly failing to deduce types when they have fewer qualifiers than the got type
- Fixed diagnostic location for unknown string escape sequence being incorrect
- Fixed type id converter expressions

### PIR
- Added linkages
	- `weak`
	- `weak_external`
- Removed `LegacyJITEngine`
- Fixed lowering to LLVMIR of globals that have a value of another global

### PCIT_core
- Fixed `SingleThreadedWorkQueue` from attempting to remove a task after there was an error in a task and the queue was force-cleared


<!---------------------------------->
<a name="v0.0.137.0"></a>
## v0.0.137.0

### Panther
- Added `while` loops
- Added `break` statements
- Added `continue` statements
- Removed old compiler implementation
- Fixed missing printing of AST for error statements
- Fixed template function args being used as function parameter types incorrectly erroring as not existent

### Misc
- Fixed build warnings for unreachable code in LLVM


<!---------------------------------->
<a name="v0.0.136.0"></a>
## v0.0.136.0
- Updated build system to satisfy [llvm-project-build v0.2.0](https://github.com/PCIT-Project/llvm-project-build/tree/main/v0.2.0)


<!---------------------------------->
<a name="v0.0.135.0"></a>
## v0.0.135.0

### Panther
- Added build targets:
	- OBJECT
	- CONSOLE_EXECUTABLE
	- WINDOWED_EXECUTABLE

### PLNK
- Added Subsystem option to Windows target specific settings
- Fixed windows args potentially referencing freed memory
- Fixed options not setting target specific settings
- Fixed windows no correctly using output file path

### Misc
- Updated to [Panther-std v0.0.3.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.3.0)


<!---------------------------------->
<a name="v0.0.134.0"></a>
## v0.0.134.0

### Panther
- Added function templates
	- function template args
	- function parameters with a type of an interface
	- function parameters with a type of a type deducer
- Fixed shadowing redefinition check sometimes emitting an error diagnostic pointing to the wrong source location
- Fixed race condition in semantic analysis when calling when analyzing an accessor operator (`.`) on an interface pointer


<!---------------------------------->
<a name="v0.0.133.1"></a>
## v0.0.133.1

### Panther
- Fixed infix operators with arguments that have a type that is an alias
- Fixed lowering to PIR of parameters have a type that is an alias of an unsigned integral having the PIR attribute of `#signed`


<!---------------------------------->
<a name="v0.0.133.0"></a>
## v0.0.133.0

### Panther
- Added support for lowering in parameters 
- Fixed fatal when lowering a discarding function call that has named returns
- Fixed crashing of constexpr functions with integer parameters


<!---------------------------------->
<a name="v0.0.132.0"></a>
## v0.0.132.0

### Panther
- Added interfaces
- Improved names of PIR registers
- Fixed crashing when printing AST of struct initializer new
- Fixed functions that have the same type and have return parameters usually incorrectly registering as different types

### PIR
- Added printing of function pointer calls
- Added printing of function types
- Fixed function pointer exprs not being considered a constant or a value
- Fixed some asserts in `Module` sometimes incorrectly saying two types were not equivalent
- Fixed lowering to LLVMIR of global arrays of certain types
- Fixed lowering to LLVMIR not including names of call expressions

### Misc
- Updated README


<!---------------------------------->
<a name="v0.0.131.2"></a>
## v0.0.131.2

### Panther
- Added checking for fluid argument to operator `~`
- Improved diagnostic error message for fluid conversion requiring truncation
- Fixed crashing when lowering to PIR of where the LHS xor RHS of an operator `<<|` is fluid
- Fixed operator `as` not properly erroring when a fluid conversion would require truncation (which caused further issues)


<!---------------------------------->
<a name="v0.0.131.1"></a>
## v0.0.131.1

### Panther
- Fixed integral wrapping operators:
	- `+%`
	- `-%`
	- `*%`

### PIR
- Fixed lowering to LLVM-IR of `@umulSat` and `@smulSat`


<!---------------------------------->
<a name="v0.0.131.0"></a>
## v0.0.131.0

### Panther
- Added prefix operators:
	- `-`
	- `!`
	- `~`
- Fixed fatal error when doing semantic analysis of compile-time functions

### PIR
- Fixed assert incorrectly stating that `@ieq` can only supports integers (it can also supports `Bool`s)


<!---------------------------------->
<a name="v0.0.130.2"></a>
## v0.0.130.2

### Panther
- Fixed a race condition in semantic analysis

### PCIT_core
- Fixed bug in `ThreadQueue::isWorking`


<!---------------------------------->
<a name="v0.0.130.1"></a>
## v0.0.130.1

### Panther
- Fixed 2 race conditions in semantic analysis
- Made project C++23 compliant
	- Project still only requires C++20 compliant compiler
- Removed `lib` directory for being extraneous


<!---------------------------------->
<a name="v0.0.130.0"></a>
## v0.0.130.0

### Panther
- Added intrinsic `@getTypeID`
- Added Type ID converter
- Added better diagnostics for incorrect operator `as`
- Fixed diagnostic location pointing for Type ID converter
- Fixed checking for correct return value of the entry function not looking through aliases


<!---------------------------------->
<a name="v0.0.129.0"></a>
## v0.0.129.0

### Panther
- Added local `when` conditionals

 
<!---------------------------------->
<a name="v0.0.128.0"></a>
## v0.0.128.0

### PCIT_core
- Added conditionals
- Removed the required ';' at end of `defer` statement
- Fixed potential compilation error


<!---------------------------------->
<a name="v0.0.127.0"></a>
## v0.0.127.0

### PCIT_core
- Added support to `Optional` for non-trivial types
- Improved the interface for `Optional`
- Added custom wait thresholds to `SpinLock`


<!---------------------------------->
<a name="v0.0.126.1"></a>
## v0.0.126.1

### Panther
- Fixed printing of AST for `else if`


<!---------------------------------->
<a name="v0.0.126.0"></a>
## v0.0.126.0

### Panther
- Added operator `as` for fluid values
- Added constexpr operator `as`
- Changed name mangling for global variables to use the letter 'g' (for global) instead of the letter 'v'


<!---------------------------------->
<a name="v0.0.125.0"></a>
## v0.0.125.0

### Panther
- Added aliases declared in function scope
- Added functions declared in function scope
- Added structs declared in function scope
- Fixed debug check for multi-threading failing incorrectly


<!---------------------------------->
<a name="v0.0.124.0"></a>
## v0.0.124.0

### Panther
- Added infix operators
	- `==`, `!=`, `<`, `<=`, `>`, `>=`
	- `&`, `|`, `^`
	- `<<`, `<<|`, `>>`
	- `+`, `+%`, `+|`
	- `-`, `-%`, `-|`
	- `*`, `*%`, `*|`
	- `/`, `%`
- Fixed compiler crashing for constexpr `@div` when `IS_EXACT` is `true`
- Fixed constexpr operator `as`


<!---------------------------------->
<a name="v0.0.123.0"></a>
## v0.0.123.0

### Panther
- Improved printing of templated types in diagnostics to include template args
- Fixed `Char` template args causing weird behavior


<!---------------------------------->
<a name="v0.0.122.0"></a>
## v0.0.122.0

### Panther
- Added overloading of operator `as`
- Fixed assert (that checks all symbol procs finished incorrectly) firing in debug mode


<!---------------------------------->
<a name="v0.0.121.2"></a>
## v0.0.121.2

### Panther
- Fixed member variables of templated structs sometimes being considered to not exist


<!---------------------------------->
<a name="v0.0.121.1"></a>
## v0.0.121.1

### Panther
- Added checking for use of a non-instantiated templated type


<!---------------------------------->
<a name="v0.0.121.0"></a>
## v0.0.121.0

### Panther
- Added operator `as`
- Fixed `TypeManager::getUnderlyingType()` for `Int`, `ISize`, `UInt`, and `USize`


<!---------------------------------->
<a name="v0.0.120.0"></a>
## v0.0.120.0

### Panther
- Added warning option when making a method call to a function that is not a method
- Fixed method call to functions that are not methods


<!---------------------------------->
<a name="v0.0.119.0"></a>
## v0.0.119.0

### Panther
- Added struct methods

### Misc
- Updated to [Panther-std v0.0.2.0](https://github.com/PCIT-Project/Panther-std/blob/main/CHANGELOG.md#v0.0.2.0)


<!---------------------------------->
<a name="v0.0.118.0"></a>
## v0.0.118.0

### Panther
- Added auto-dereferencing accessor operator
- Combined `@fToI` and `@fToUI`
- Combined `@iToF` and `@uiToF`


<!---------------------------------->
<a name="v0.0.117.4"></a>
## v0.0.117.4

### Panther
- Fixed requiring the definition of the base if the type is a pointer
- Fixed diagnostic locations of `new` expressions pointing to the type instead of the keyword `new`


<!---------------------------------->
<a name="v0.0.117.3"></a>
## v0.0.117.3

### Panther
- Fixed constexpr struct initializer


<!---------------------------------->
<a name="v0.0.117.2"></a>
## v0.0.117.2

### Panther
- Fixed circular dependency detection error diagnostic not always giving correct information (declaration vs definition)


<!---------------------------------->
<a name="v0.0.117.1"></a>
## v0.0.117.1

### Panther
- Added more information to circular dependency detection error diagnostic
- Fixed circular dependency checking methods with the declarations containing the parent struct
- Fixed fatal error caused by trying to a struct with all members being zero-sized
- Fixed many issues with empty structs


<!---------------------------------->
<a name="v0.0.117.0"></a>
## v0.0.117.0

### Panther
- Added struct initializer new expressions
- Added constexpr accessor

### PIR
- Changed `@branch` to `@jump`
- Changed `@condBranch` to `@branch`


<!---------------------------------->
<a name="v0.0.116.1"></a>
## v0.0.116.1

### Panther
- Fixed various bugs by updating to [Evo v1.30.1](https://github.com/12Thanjo/Evo/blob/main/CHANGELOG.md#v1.30.1)


<!---------------------------------->
<a name="v0.0.116.0"></a>
## v0.0.116.0

### Panther
- Added struct member variables
- Added struct attributes `#ordered` and `#packed`
- Added variable attribute `#global`
- Fixed declaring local variables with initializer values
- Fixed parsing of function parameter `this` with a default kind
- Fixed race condition in semantic analysis


<!---------------------------------->
<a name="v0.0.115.0"></a>
## v0.0.115.0

### Panther
- Added prefix operators `&` and `&|`
- Added postfix operator `.*`
- Fixed type deducers when they have qualifiers


<!---------------------------------->
<a name="v0.0.114.0"></a>
## v0.0.114.0

### Panther
- Added arithmetic intrinsics:
	- `@add`, `@addWrap`, `@addSat`, `@fadd`
	- `@sub`, `@subWrap`, `@subSat`, `@fsub`
	- `@mul`, `@mulWrap`, `@mulSat`, `@fmul`
	- `@div`, `@fdiv`
	- `@rem`, `@fneg`
- Added comparison intrinsics:
	- `@eq`, `@neq`
	- `@lt`, `@lte`
	- `@gt`, `@gte`
- Added bitwise intrinsics:
	- `@and`, `@or`, `@xor`
	- `@shl`, `@shlSat`, `@shr`
	- `@bitReverse`
	- `@bSwap`
	- `@ctPop`
	- `@ctLZ`, `@ctTZ`
- Added type traits intrinsics:
	- `@bitWidth`
- Added constexpr execution type conversion intrinsics:
	- `@trunc`, `@ftrunc`
	- `@sext`, `@zext`, `@fext`
	- `@iToF`, `@uiToF`, `@fToI`, `@fToUI`

### PIR
- Added bitwise instructions:
	- `@bitReverse`
	- `@bSwap`
	- `@ctPop`
	- `@ctLZ`
	- `@ctTZ`


<!---------------------------------->
<a name="v0.0.113.0"></a>
## v0.0.113.0

### Panther
- Added `defer`/`errorDefer` statements
- Added `unreachable` statements
- Added block statements
- Added missing checks for scope being terminated
- Transitioned Panther standard library to using new standalone project ([Panther-std](https://github.com/PCIT-Project/Panther-std))
- Fixed fatal on certain invalid statements in symbol proc building


<!---------------------------------->
<a name="v0.0.112.0"></a>
## v0.0.112.0

### Panther
- Added local variables
- Added checking for constexpr block expressions


<!---------------------------------->
<a name="v0.0.111.0"></a>
## v0.0.111.0

### Panther
- Added checking for use of runtime identifiers in constexpr functions
- Added support for const variables in constexpr functions
- Changed attribute `#runtime` to `#rt`

### PIR
- Added external global variables


<!---------------------------------->
<a name="v0.0.110.0"></a>
## v0.0.110.0

### Panther
- Added except parameters to `try/else` expressions
- Added checking that except expression in `try/except` expression is ephemeral
- Fixed PIR of function error parameter not having attributes

### PIR
- Fixed `Agent::createMemcpy()` emitting incorrect number of bytes to copy


<!---------------------------------->
<a name="v0.0.109.0"></a>
## v0.0.109.0

### Panther
- Added block expressions
- Allowed `this` parameters to have default parameter kind (`read`)
- Changed syntax of block expressions to allow for returning multiple values
- Fixed race condition in semantic analysis

### PCIT_core
- Fixed race condition in `ThreadQueue::isWorking()`


<!---------------------------------->
<a name="v0.0.108.1"></a>
## v0.0.108.1

### Panther
- Added checking for attributes in the wrong place in parser
- Fixed fatal error when selecting function overload failed for an intrinsic function
- Fixed fatal error when encountering an error in semantic analysis of a call to a template intrinsic function


<!---------------------------------->
<a name="v0.0.108.0"></a>
## v0.0.108.0

### Panther
- Added `try/else` expressions
- Removed destructive move


<!---------------------------------->
<a name="v0.0.107.1"></a>
## v0.0.107.1

### Panther
- Fixed constexpr function call parameter being given the wrong value for any integer type width other than 256 (not including `Char` or `Bool`)
- Fixed fatal error when lowering constexpr/runtime function call to a function with named return value when in not an assignment


<!---------------------------------->
<a name="v0.0.107.0"></a>
## v0.0.107.0

### Panther
- Added support for constexpr function calls with named return values

### PIR
- Added parameter attributes:
	- `#unsigned`
	- `#signed`
	- `#ptrNoAlias`
	- `#ptrNonNull`
	- `#ptrDereferencable(n)`
	- `#ptrReadOnly`
	- `#ptrWriteOnly`
	- `#ptrWritable`
	- `#ptrRVO(type)`


<!---------------------------------->
<a name="v0.0.106.0"></a>
## v0.0.106.0

### Panther
- Added output target of printing LLVMIR


<!---------------------------------->
<a name="v0.0.105.0"></a>
## v0.0.105.0

### Panther
- Added assignment
- Added multi-assignment
- Added discarding assignment
- Optimized ABI to not include function parameters of types that are size 0
- Fixed lowering of calls to functions that have named return values
- Fixed multi-assigns silently failing if an assignment target was something else besides an identifier or a discard (`_`)


<!---------------------------------->
<a name="v0.0.104.0"></a>
## v0.0.104.0

### Panther
- Added template expression parameters type allowed to be a previous template type parameter
- Fixed when conditionals not being allowed at global scope


<!---------------------------------->
<a name="v0.0.103.0"></a>
## v0.0.103.0

### Panther
- Added parameter expressions
- Added support for calling functions as constexpr values with parameters
- Added checking that argument of `move` is mutable

### PIR
- Fixed asserts in `Agent::createCalcPtr` not allowing for non-aggregate types


<!---------------------------------->
<a name="v0.0.102.0"></a>
## v0.0.102.0

### Panther
- Added type conversion intrinsics
	- `@bitCast`
	- `@trunc`, `@ftrunc`
	- `@sext`, `@zext`, `@fext`
	- `@iToF`, `@uiToF`, `@fToI`, `@fToUI`
- Fixed `@sizeOf` not including padding for integers with a width larger than 64


<!---------------------------------->
<a name="v0.0.101.1"></a>
## v0.0.101.1

### Panther
- Changed syntax to create type alias to `type alias {IDENT} = {TYPE};` (from `alias {IDENT} = {TYPE};`)
- Fixed circular dependency checking not checking direct self dependency


<!---------------------------------->
<a name="v0.0.101.0"></a>
## v0.0.101.0

### Panther
- Added intrinsic function `@sizeOf`


<!---------------------------------->
<a name="v0.0.100.0"></a>
## v0.0.100.0

### Panther
- Added operator `copy`
- Added operator `move`


<!---------------------------------->
<a name="v0.0.99.0"></a>
## v0.0.99.0

### Panther
- Added type deducers


<!---------------------------------->
<a name="v0.0.98.1"></a>
## v0.0.98.1

### Panther
- Fixed default diagnostic callback location pointing sometimes getting spacing incorrect and sometimes crashing (OOB error)
- Fixed assert failing incorrectly in semantic analysis
- Fixed template parameters not being found within scope
- Fixed semantic analysis saying a symbol didn't exist if there was an error in that symbol

### PIR
- Fixed race condition in `JITEngine`


<!---------------------------------->
<a name="v0.0.98.0"></a>
## v0.0.98.0

### Panther
- Added build system
- Added function call statements
- Added generation and running of entry function via JIT
- Added Assembly output
- Removed leftover breakpoint when type mismatch was detected in semantic analysis

### Panther STD
- Added build sub-library

### PIR
- Added `@abort` instruction
- Fixed converting global variables of type `Bool` and `Ptr` with a value of `zeroinit` to LLVM


<!---------------------------------->
<a name="v0.0.97.0"></a>
## v0.0.97.0

### Panther
- Move constexpr-execution from `pir::Interpreter` to `pir::JITEngine`
- Changed the function ABI to have error return params be a packed struct instead of separate parameters
- Fixed race condition in `TypeManager`

### PIR
- Changed `FunctionDecl` to `ExternalFunction`
- Removed `Interpreter` in favor of the new `JITEngine`
	- Note: it will probably come back in some form in the long-term future

### Misc
- Changed from using `bool` as error return value to `evo::Result<>`


<!---------------------------------->
<a name="v0.0.96.0"></a>
## v0.0.96.0

### PIR
- Created new `JITEngine` (old one is currently present in `LegacyJITEngine`)
- Fixed `ModulePrinter` not printing out the base location of a `@calPtr` instruction
- Fixed `ModulePrinter` printing global value expression and function pointers with a `@` prefix instead of `&`
- Fixed some minor memory leaks 

### Misc
- Removed BUILDING.md and pointed the link to the builing instructions that's on the README to [https://www.pcitproject.org/site/build.html](https://www.pcitproject.org/site/build.html)
- Added a link on the README to the PIR documentation
- Fixed the link to the pcitproject.org home page on the README


<!---------------------------------->
<a name="v0.0.95.0"></a>
## v0.0.95.0

### Panther
- Fixed missing token string for destructive move

### PIR
- Fixed fatal errors when erasing expressions from basic blocks

### Misc
- Upgraded LLVM from 18.1.1 to 20.1.1
- Upgraded Premake build system from 5.0-beta2 to 5.0-beta5
- Improved / updated build instructions and script
- Changed enums to match Panther style


<!---------------------------------->
<a name="v0.0.94.0"></a>
## v0.0.94.0

### Panther
- Added constexpr execution of functions
- Added checks for proper value stages
- Fixed 2 race conditions in semantic analysis

### PIR
- Added `Interpreter`

### PCIT_core
- Added `StepVector`


<!---------------------------------->
<a name="v0.0.93.0"></a>
## v0.0.93.0

### Panther
- Added `error` statements
- Added better diagnostics when there is a function overload collision 
- Added checking for float literal ending in a `.`
- Added checking for implicitly-typed `var` and `const` variables having a value of a fulid literal
- Added checking for newlines and tabs in character literals
- Swapped definitions of language terms `comptime` and `constexpr`
- Improved PIR code generation for function parameters (removing unnecessary `@alloca`s)
- Slight tweaks to CONTRIBUTING.md
- Fixed race condition in semantic analysis where sometimes not all overloads of a function were considered
- Fixed code generation for functions with an unnamed return value and error return
- Fixed fatal error when generating code for function that has an unnamed error return param
- Fixed literal integer and literal float scientific notation for when the exponent is `1`
- Fixed assert going off incorrectly in lowering to PIR when using `def` variables


<!---------------------------------->
<a name="v0.0.92.0"></a>
## v0.0.92.0

### Panther
- Added `return` statements


<!---------------------------------->
<a name="v0.0.91.0"></a>
## v0.0.91.0

### Panther
- Added lowering to PIR
- Fixed semantic analysis incorrectly saying a fluid float needed to be truncated when the target type is `F128`
- Fixed `TypeManager::sizeOf()` for float types

### PIR
- Fixed type checking debug asserts in `Module::createGlobalArray`, `Module::createGlobalStruct`, and `Module::createGlobalVar`
- Fixed stmt name de-duplicator / static automatic name-er not taking `@alloca`s into account


<!---------------------------------->
<a name="v0.0.90.0"></a>
## v0.0.90.0

### Panther
- Added functions


<!---------------------------------->
<a name="v0.0.89.1"></a>
## v0.0.89.1

### Panther
- Fixed race condition in semantic analysis
- Fixed issues with multiple template instantiations of a single type


<!---------------------------------->
<a name="v0.0.89.0"></a>
## v0.0.89.0

### Panther
- Added struct templates
- Added checking for shadowing
- Fixed semantic analysis sometimes incorrectly requiring that a struct member have the `#pub` attribute to be used
- Fixed struct members within a when conditional being put into the wrong scope level
- Fixed fatal error when statement is two or more when-conditional deep and the when-conditional path for that symbol was not taken
- Fixed circular dependency diagnostics having the locations switched
- Fixed identifier lookup not looking in all required scope levels
- Slight improvement to printing the AST of templated types

### PIR
- Changed assembly output from AT&T to Intel

### PCIT_core
- Fixed race condition in `ThreadQueue::isWorking()`


<!---------------------------------->
<a name="v0.0.88.0"></a>
## v0.0.88.0

### Panther
- Added checking for empty template parameter blocks


<!---------------------------------->
<a name="v0.0.87.0"></a>
## v0.0.87.0

### Panther
- Added parsing of function parameter default values
- Added parsing of template parameter default values
- Added parsing of function error return parameter blocks


<!---------------------------------->
<a name="v0.0.86.0"></a>
## v0.0.86.0

### Panther
- Added struct namespaces
- Fixed fluid literals not implicitly converting when the expected type was an integral
- Fixed semantic analysis sometimes deadlocking
- Fixed 3 race conditions in semantic analysis
- Fixed type checking when the type of the value is an alias

### PCIT_core
- Fixed race condition in `ThreadQueue::isWorking()`


<!---------------------------------->
<a name="v0.0.85.0"></a>
## v0.0.85.0

### Panther
- Added semantic analysis of initializer values


<!---------------------------------->
<a name="v0.0.84.1"></a>
## v0.0.84.1

### Panther
- Changed alias to not allow being `Void`
- Fixed declaration and definition of alias not being properly separated
- Fixed not checking for / waiting for definition of symbol if declaration was already completed


<!---------------------------------->
<a name="v0.0.84.0"></a>
## v0.0.84.0

### Panther
- Added aliases
- Added checking that module variables are `def`
- Fixed `def variables` not being type checked
- Fixed implicit conversion of fluid integral checking for integral types > 256


<!---------------------------------->
<a name="v0.0.83.2"></a>
## v0.0.83.2

### Panther
- Made `def variables` not allow for declaration and definition to be separate
- Fixed race condition


<!---------------------------------->
<a name="v0.0.83.1"></a>
## v0.0.83.1

### Panther
- Fixed variable declarations not being added to sema buffer until definition


<!---------------------------------->
<a name="v0.0.83.0"></a>
## v0.0.83.0

### Panther
- Added semantic analysis of when conditionals


<!---------------------------------->
<a name="v0.0.82.0"></a>
## v0.0.82.0
Removed dependency analysis and added the symbol proc stage in its place. Doing this required re-doing semantic analysis.

### Panther
- Added semantic analysis of global variables
- Added support for `@import`


<!---------------------------------->
<a name="v0.0.81.0"></a>
## v0.0.81.0

### Panther
- Added circular dependency detection
- Fixed dependency analysis of struct members
- Fixed printing of dependencies that are a struct, alias, or typedef


<!---------------------------------->
<a name="v0.0.80.0"></a>
## v0.0.80.0

### Panther
- Added `move!` and `forward`
- Added semantic analysis of global variables

### Misc
- Updated README with the new domain for the website ([www.pcitproject.org](https://www.pcitproject.org/home/site.html))


<!---------------------------------->
<a name="v0.0.79.0"></a>
## v0.0.79.0

### Panther
- Added dependency analysis
- Added framework of semantic analysis

### PCIT_core
- Fixed various issues with `ThreadQueue`
- Fixed race condition in `SyncLinearStepAlloc`

### Misc
- Updated README to remove the word `compiled` from the Panther tagline
- Fixed pthr_old not compiling


<!---------------------------------->
<a name="v0.0.78.1"></a>
## v0.0.78.1
- Added custom anchors to CHANGELOG


<!---------------------------------->
<a name="v0.0.78.0"></a>
## v0.0.78.0
Renamed "Panther" to "Panther-old" and started a new Panther project. This is because adding the dependency analysis stage and supporting the build system (the differing in the way `@import` needs to work) requires a rework of the semantic analysis as well as the work management system in `Context`.

### Panther
- Added tokenization
- Added parsing
- Added standard library

### PCIT_core
- Added `ThreadQueue`
- Fixed issue with `ThreadPool` never registering as finished working when it is given more data than it has workers

### Misc
- Updated README to have correct path to main of `pthr`


<!---------------------------------->
<a name="v0.0.77.0"></a>
## v0.0.77.0

### Panther
- Added parsing of struct declarations
- Changed sytax of labeled block
	-  from `{->IDENT /*...*/ }` to `{->(IDENT) /*...*/ }`
	-  from `{->IDENT<{TYPE}> /*...*/ }` to `{->(IDENT: TYPE) /*...*/ }`

### pthr
- Fixed printing of AST statement block when empty


<!---------------------------------->
<a name="v0.0.76.0"></a>
## v0.0.76.0

### Panther
- Added typedef declarations
- Added operator `new`
- Fixed fatal error when printing AST `zeroinit`
- Fixed implicit conversion of fluid values checking for `USize`, `ISize`, `Int`, `UInt`


<!---------------------------------->
<a name="v0.0.75.1"></a>
## v0.0.75.1

### Panther
- Updated comptime executor to use PIR
- Fixed generating linkage and calling convention functions when lowering to PIR for JITing


<!---------------------------------->
<a name="v0.0.75.0"></a>
## v0.0.75.0

### Panther
- Added `!` operator
- Added `-` (negate) operator
- Added `~` operator
- Added checking that implicit conversion of fluid values is valid (checking that no truncation required)
- Fixed `@trunc` converting to `Bool` (and by extension `as` operator from integers)
- Fixed `@ftoui` converting to `Bool` (and by extension `as` operator from floats)
- Fixed `CInt` and `CLong` being switched

### pthr
- Diagnostic messages now show filepaths as relative

### PIR
- Added function pointers
- Fixed printing of `@and`, `@or`, and `@xor`
- Fixed printing of global var expressions
- Replaced the `#mayWrap` attribute with `#nsw` (no signed wrap) and `#nuw` (no unsigned wrap)


<!---------------------------------->
<a name="v0.0.74.0"></a>
## v0.0.74.0

### Panther
- Added operators:
	- `&`
	- `|`
	- `^`
	- `<<`
	- `<<|`
	- `>>`
- Added support of lowering of:
	- `@and`
	- `@or`
	- `@xor`
	- `@shl`
	- `@shlSat`
	- `@shr`
- Fixed `@shlSat` having unused boolean template parameter
- Fixed fatal error when using multiple different checked math operations

### PIR
- Added bitwise instructions:
	- `@and`
	- `@or`
	- `@xor`
	- `@shl`
	- `@sshlsat`, `@ushlsat`
	- `@sshr`, `@ushr`


<!---------------------------------->
<a name="v0.0.73.0"></a>
## v0.0.73.0

### Panther
- Added support of lowering of:
	- `@eq`, `@neq`
	- `@lt`, `@lte`
	- `@gt`, `@gte`

### PIR
- Added comparison instructions:
	- `@ieq`, `@feq`
	- `@ineq`, `@fneq`
	- `@slt`, `@ult`, `@flt`
	- `@slte`, `@ulte`, `@flte`
	- `@sgt`, `@ugt`, `@fgt`
	- `@sgte`, `@ugte`, `@fgte`


<!---------------------------------->
<a name="v0.0.72.0"></a>
## v0.0.72.0

### Panther
- Added support for lowering of:
	- `@addSat`
	- `@sub`, `@subWrap`, `@subSat`, `@fsub`
	- `@mul`, `@mulWrap`, `@mulSat`, `@fmul`
	- `@div`, `@fdiv`, `@rem`
- Fixed fatal error when compiling an if statement that requires branches in the block

### pthr
- Added the `PrintAssembly` build target
- Added the `Assembly` build target

### PIR
- Added arithmetic instructions:
	- `@saddSat`, `@uaddSat`
	- `@sub`, `@ssubWrap`, `@usubWrap`, `@ssubSat`, `@usubSat`, `@fsub`
	- `@mul`, `@smulWrap`, `@umulWrap`, `@smulSat`, `@umulSat`, `@fmul`
	- `@sdiv`, `@udiv`, `@fdiv`
	- `@srem`, `@urem`, `@frem`


<!---------------------------------->
<a name="v0.0.71.0"></a>
## v0.0.71.0

### Panther
- Added support for lowering of:
	- function calls
	- type conversion intrinsics
	- type traits intrinsics
	- multi-assign
	- conditionals
	- `@breakpoint`
	- `@_printHelloWorld`
	- `@add`, `@addWrap`, `@fadd`
- Fixed lowering of loading local variables
- Panic messages when executing the `Run` build target are now emitted as a diagnostic instead of going directly to stdout

### PIR
- Fixed fatal errors caused by lowering a function to LLVM-IR with parameters when multiple functions exist in the module
- Fixed fatal errors when lowering a float value when the `core::GenericFloat` didn't match the width of the type
- Fixed `@fadd` instructions not being created correctly
- Fixed formatting issue when printing type conversion instructions
- Fixed `@uAddWrap` incorrectly being printed as `@sAddWrap`
- Fixed `@uAddWrap` being lowered to LLVM-IR as `@llvm.sadd.with.overflow()`
- Fixed `@uAddWrap` and `@sAddWrap` wrapped values when lowered to LLVM-IR being the result
- Fixed compile-error that would occur when building an optimized build

### PCIT_core
- Fixed fatal errors around iteration of `StepAlloc`


<!---------------------------------->
<a name="v0.0.70.0"></a>
## v0.0.70.0

### Panther
- When emitting `main` function, it now correctly returns `CInt`

### PIR
- Added type conversion instructions
	- `@bitCast`
	- `@trunc`, `@ftrunc`
	- `@sext`, `@zext`, `@fext`
	- `@itof`, `@uitof`, `@ftoi`, `@ftoui`
- Added removal of `@calcPtr` instructions when all indices are 0 in the instCombine pass


<!---------------------------------->
<a name="v0.0.69.0"></a>
## v0.0.69.0

### PIR
- Added the `@fAdd` instruction
	- can no longer use the `@add` instruction for floats
- Condensed Signed and Unsigned into Integer
- Split `@addWrap` into `@sAddWrap` and `@uAddWrap`


<!---------------------------------->
<a name="v0.0.68.0"></a>
## v0.0.68.0

### Panther
- Added printing PIR
	- Not all features are completely supported
- Added checking for moving a non-mutable value

### pthr
- Added the `PrintPIR` build target

### PIR
- Fixed fatal errors when lowering to LLVM-IR when multiple functions are defined

### pirc
- Added logo to output


<!---------------------------------->
<a name="v0.0.67.0"></a>
## v0.0.67.0

### PIR
- Added `@breakpoint` instruction
- Added `@unreachable` instruction
- Added `@condBranch` instruction


<!---------------------------------->
<a name="v0.0.66.0"></a>
## v0.0.66.0

### PIR
- Added `@calcPtr` instruction
- Fixed fatal error when compiling an array type into LLVM-IR


<!---------------------------------->
<a name="v0.0.65.0"></a>
## v0.0.65.0

### Plnk
- Added the Plnk project. General project layout has been created
- Added basic linking for Windows


<!---------------------------------->
<a name="v0.0.64.0"></a>
## v0.0.64.0

### PIR
- Added lowering to assembly
- Added lowering to object file
- Added LLVM default optimization passes


<!---------------------------------->
<a name="v0.0.63.0"></a>
## v0.0.63.0

### PIR
- Added struct and array values for global vars


<!---------------------------------->
<a name="v0.0.62.1"></a>
## v0.0.62.1

### Misc
- Updated the README to point to the [PCIT website](pcit-project.github.io).


<!---------------------------------->
<a name="v0.0.62.0"></a>
## v0.0.62.0

### PIR
- Added string values for global vars
- Added alignment to global variables in LLVM-IR output
- Fixed some size and alignment calculations


<!---------------------------------->
<a name="v0.0.61.1"></a>
## v0.0.61.1

### PIR
- Fixed memory corruption issue


<!---------------------------------->
<a name="v0.0.61.0"></a>
## v0.0.61.0

### PIR
- Added `@load` and `@store` instructions
- Adjusted positioning of statement attributes
- Fixed statement automatic naming for `@addWrap` when result and wrapped names are the same not being unique


<!---------------------------------->
<a name="v0.0.60.1"></a>
## v0.0.60.1

### PIR
- Fixed various bugs and fatal errors around stmt passes and reverse stmt passes in `PassManager`
- Fixed fatal error around erasing `Expr`s


<!---------------------------------->
<a name="v0.0.60.0"></a>
## v0.0.60.0

### PIR
- Added the ability for `Agent` to insert at any index within the basic block
- Added optimization to convert `@addWrap` to `@add` if wrapped value isn't used
- Added various debug asserts
- Fixed fatal error when adding statements during a statement pass
- Fixed various compiler warnings


<!---------------------------------->
<a name="v0.0.59.0"></a>
## v0.0.59.0

### PIR
- Added `@addWrap` instruction


<!---------------------------------->
<a name="v0.0.58.0"></a>
## v0.0.58.0

### PIR
- Added `JITEngine`
- Added setting of OS and Architecture
- Fixed fatal error when a function doesn't have any allocas


<!---------------------------------->
<a name="v0.0.57.0"></a>
## v0.0.57.0

### PIR
- Added lowering to LLVMIR
- Changed `@br` to `@branch`


<!---------------------------------->
<a name="v0.0.56.0"></a>
## v0.0.56.0

### PIR
- Added `alloca` statements
- Added `passes::removeUnusedStmts`
- Added reverse stmt passes to `PassManager`
- Added local name collision (registers, basic blocks, params) prevention and automatic naming of statements and blocks
- Added checking for name collisions of globals
- Added checking of valid names
- Added printing of non-standard function and global names
- Fixed `Agent::createRetInst()` not appending to the target basic block


<!---------------------------------->
<a name="v0.0.55.0"></a>
## v0.0.55.0
- Updated License to Apache License v2.0 with LLVM and PCIT exceptions
- Fixed LLVM license missing


<!---------------------------------->
<a name="v0.0.54.1"></a>
## v0.0.54.1

### PIR
- Made most functions of `Agent` const
- Modified API of `PassManager` passes to `const Agent&` instead of `Agent&`
- Removed `;`s from printing
- Fixed printing of `@add` instruction
- Fixed potential issues when multi-threading `PassManager`


<!---------------------------------->
<a name="v0.0.54.0"></a>
## v0.0.54.0

### PIR
- Added `Agent`
- Added `ReaderAgent`
- Modified API of `PassManager` passes to use `Agent`s
- Moved expr creation and reading from `Module` and `Function` to `Agent` and `ReaderAgent`
- Replacing instructions now properly deletes the replaced instruction


<!---------------------------------->
<a name="v0.0.53.0"></a>
## v0.0.53.0

### PIR
- Added `PassManager`
- Added `passes::instCombine`
	- `passes::instSimplify`
	- `passes::constantFolding`

### PCIT_core
- Added `SpinLock`
- Added `ThreadPool`


<!---------------------------------->
<a name="v0.0.52.0"></a>
## v0.0.52.0

### PIR
- Added the PIR project. General project layout has been created

### PCIT_core
- Added `StepAlloc`
- Added the ability to iterate over `LinearStepAlloc`
- Added `Printer` support printing to `std::string` as an option
- Added format arg versions of `Printer::print()` and `Printer::println()`


<!---------------------------------->
<a name="v0.0.51.0"></a>
## v0.0.51.0

### Panther
- Added `while` loops
- Fixed fatal error when printing AST of conditional (`if` and `when`)
- Fixed `as` expressions sometimes being considered as not ephemeral


<!---------------------------------->
<a name="v0.0.50.1"></a>
## v0.0.50.1

### Panther
- Fixed comptime arithmetic operators not always being precomputed correctly
- Fixed comptime logical operators not always being precomputed correctly


<!---------------------------------->
<a name="v0.0.50.0"></a>
## v0.0.50.0

### Panther
- Added bitwise intrinsic functions:
	- `@and`
	- `@or`
	- `@xor`
	- `@shl`
	- `@shlSat`
	- `@shr`


<!---------------------------------->
<a name="v0.0.49.0"></a>
## v0.0.49.0

### Panther
- Added logical operators:
	- `==`
	- `!=`
	- `<`
	- `<=`
	- `>`
	- `>=`
- Added logical intrinsic functions:
	- `@eq`
	- `@neq`
	- `@lt`
	- `@lte`
	- `@gt`
	- `@gte`
- Added type trait intrinsic function `@isBuiltin`
	

<!---------------------------------->
<a name="v0.0.48.0"></a>
## v0.0.48.0

### Panther
- Added support for arithmetic operators
- Added support for fluid `def` variables
	- `def` variables that have the value of a fluid literal and use type-inference act as fluid


<!---------------------------------->
<a name="v0.0.47.0"></a>
## v0.0.47.0

### Panther
- Added support for all arithmetic intrinsics to be run at compile-time
- Added support for checked arithmetic in compile-time executed functions
- Fixed fatal error when using `as` operator with type `BF16`


<!---------------------------------->
<a name="v0.0.46.0"></a>
## v0.0.46.0

### Panther
- Added arithmetic intrinsic functions:
	- `@add`
	- `@addWrap`
	- `@addSat`
	- `@fadd`
	- `@sub`
	- `@subWrap`
	- `@subSat`
	- `@fsub`
	- `@mul`
	- `@mulWrap`
	- `@mulSat`
	- `@fmul`
	- `@div`
	- `@fdiv`
	- `@rem`
- Added new settings to `Context::Config`
	- `addSourceLocations`
	- `checkedArithmetic`
- Improved performance of compile-time execution
- Renamed some intrinsics:
	- `@TruncFloatPoint` -> `@ftrunc`
	- `@ExtFloatPoint` -> `@fext`
	- `@IntegralToFloatPoint` -> `@itof`
	- `@UIntegralToFloatPoint` -> `@uitof`
	- `@FloatPointToIntegral` -> `@ftoi`
	- `@FloatPointToUIntegral` -> `@ftoui`
- Fixed `@isFloatingPoint` incorrectly being an unknown intrinsic


<!---------------------------------->
<a name="v0.0.45.0"></a>
## v0.0.45.0

### Panther
- Added `as` operator
- Improved error recovery of conditionals
- Fixed underlying type of `RawPtr` being `UI64` (should be `RawPtr`)
- Fixed `@bitCast` between integrals and pointers


<!---------------------------------->
<a name="v0.0.44.0"></a>
## v0.0.44.0

### Panther
- Added type conversion intrinsics:
	- `@trunc`
	- `@truncFloatPoint`
	- `@sext`
	- `@zext`
	- `@extFloatPoint`
	- `@integralToFloatPoint`
	- `@uintegralToFloatPoint`
	- `@floatPointToIntegral`
	- `@floatPointToUIntegral`


<!---------------------------------->
<a name="v0.0.43.0"></a>
## v0.0.43.0

### Panther
- Added `alias` declarations
- Added primitive-type `TypeID`
- Added intrinsic function `@getTypeID`
- Added Type ID conversion expression
- Improved rules around read-only-ness of chained type qualifiers
- Fixed fatal error when creating a global variable of type `CLongDouble` that was set to `zeroinit`
- Fixed fatal error caused by error when parsing a type
- Fixed incorrect error diagnostic being emitted that the function scope was terminated after a sub-function declaration
- Fixed fatal error when trying to run a compile-time function declared inside a runtime function

### Misc
- Updated README to move Panther example to new [PCIT website](pcit-project.github.io)


<!---------------------------------->
<a name="v0.0.42.0"></a>
## v0.0.42.0

### Panther
- Added intrinsics:
	- `@isSameType`
	- `@isTriviallyCopyable`
	- `@isTriviallyDestructable`
	- `@isPrimitive`
	- `@isIntegral`
	- `@isFloatingPoint`
	- `@bitCast`
- Added checking for `@sizeOf` of type `Void`
- Fixed else blocks of `when` conditionals always considering stmts inside to be in global scope
- Fixed incorrect fatal error when using some value kinds as the assignment value in a variable declaration


<!---------------------------------->
<a name="v0.0.41.2"></a>
## v0.0.41.2

### Panther
- Added checking for circular dependencies in comptime
- Added support for comptime functions that return `Bool`, `Char`, `F32`, and `F64`
- Fixed printing of type of literal integers and literal floats


<!---------------------------------->
<a name="v0.0.41.1"></a>
## v0.0.41.1

### Panther
- Fixed fatal error when calling a templated function as a comptime value
- Fixed fatal error when calling functions in comptime not declared before usage


<!---------------------------------->
<a name="v0.0.41.0"></a>
## v0.0.41.0

### Panther
- Added compile-time execution
	- Just proof of concept
	- Not all required checking or features are implemented
- Fixed termination checking for conditionals without `else` blocks

### PCIT_core
- Added `GenericInt`
- Added `GenericFloat`
- Added `GenericValue`


<!---------------------------------->
<a name="v0.0.40.1"></a>
## v0.0.40.1

### Panther
- Fixed `def` variables defined in local scope being emitted


<!---------------------------------->
<a name="v0.0.40.0"></a>
## v0.0.40.0

### Panther
- Fixed fatal error with usage of templated functions
- Improved performance around memory allocations / reallocations
- Fixed `TypeManager` not deallocating memory for function types

### PCIT_core
- Added `LinearStepAlloc`


<!---------------------------------->
<a name="v0.0.39.0"></a>
## v0.0.39.0

### Panther
- Added the `#runtime` function attribute
- Added read-only address-of operator (`&|`)
- Added checking for type inference of an initializer value
	- Also fixes a fatal error caused by attempting to do type inference of an initializer value
- Removed conditional argument from attribute `#mustLabel`
- Improved / simplified error diagnostic messages about missing attributes
- Fixed fatal error caused by declaring function overloads with different number of parameters
- Fixed calling an overloaded functions causing a diagnostic to be emitted that it is not callable
- Fixed fatal error caused by in some cases having a type mismatch in a failed overload resolution
- Fixed fatal error when printing `...` token

### Misc
- Slight tweaks to README


<!---------------------------------->
<a name="v0.0.38.0"></a>
## v0.0.38.0

### Panther
- Added conditional argument to attributes:
	- `#pub`
	- `#mustLabel`
- Added checking for if attributes were already set
- Added support for attributes to have 2 arguments
- Added checking of valid attribute arguments
- Fixed a function being marked as `#entry` being templated not being properly handled


<!---------------------------------->
<a name="v0.0.37.2"></a>
## v0.0.37.2

### Panther
- Added checking for initializer values being used as function call expression arguments
- Fixed diagnostic being emitted that the intrinsic `@import` was unknown if the call was a statement


<!---------------------------------->
<a name="v0.0.37.1"></a>
## v0.0.37.1

### Panther
- Added intrinsic function `@_printHelloWorld`

### pthr
- Added nicer logo when compiling in verbose mode


<!---------------------------------->
<a name="v0.0.37.0"></a>
## v0.0.37.0

### Panther
- Added support for intrinsic functions
- Added intrinsic function `@breakpoint`
- Added intrinsic function `@sizeOf`


<!---------------------------------->
<a name="v0.0.36.1"></a>
## v0.0.36.1

### Panther
- Fixed fatal error when calling a function pointer that as a statement


<!---------------------------------->
<a name="v0.0.36.0"></a>
## v0.0.36.0

### Panther
- Added `if` conditionals
- Added `unreachable` statements
- Added checking that a function that doesn't return `Void` is terminated
- Fixed checking of termination in scoped statement blocks
- Fixed breakpoint being thrown when attempting to dereference a value that's not a pointer


<!---------------------------------->
<a name="v0.0.35.0"></a>
## v0.0.35.0

### Panther
- Added `when` conditionals (compile time conditionals - doesn't open a new scope)
- Added parsing of `if` conditionals

### Misc
- Improved README


<!---------------------------------->
<a name="v0.0.34.0"></a>
## v0.0.34.0

### Panther
- Added local scope statement blocks
- Added explicit typing of block expressions


<!---------------------------------->
<a name="v0.0.33.0"></a>
## v0.0.33.0

### Panther
- Added global variables
- Added checking of valid variable attributes
- Fixed identifier re-declaration diagnostic not always adding the "First defined here" info
- changed wrapping arithmetic operator syntax from `@` to `%`
	- `+@`  -> `+%`
	- `+@=` -> `+%=`
	- `-@`  -> `-%`
	- `-@=` -> `-%=`
	- `*@`  -> `*%`
	- `*@=` -> `*%=`


<!---------------------------------->
<a name="v0.0.32.0"></a>
## v0.0.32.0

### Panther
- Added function pointers
	- Note: there is no way to write a function pointer type yet
- Fixed fatal error when copying or moving a function
- Made various improvements to some diagnostic messages


<!---------------------------------->
<a name="v0.0.31.1"></a>
## v0.0.31.1

### Panther
- Fixed function overloads not respecting differences in parameter kinds
- Fixed fatal error when taking the address of an expression with multiple values


<!---------------------------------->
<a name="v0.0.31.0"></a>
## v0.0.31.0

### Panther
- Added function overloading
- Fixed diagnostic source locations from failing to match function overload
- Fixed fatal error when returning a value in a function that has return type `Void`


<!---------------------------------->
<a name="v0.0.30.1"></a>
## v0.0.30.1

### Panther
- Fixed fatal error messages caused by setting a single value with multiple values (multiple return param function)


<!---------------------------------->
<a name="v0.0.30.0"></a>
## v0.0.30.0

### Panther
- Added multiple function return parameters
- Added checking that entry function does not have named return parameter
- Fixed discarding of a return value of a function with a named return parameter


<!---------------------------------->
<a name="v0.0.29.0"></a>
## v0.0.29.0

### Panther
- Added support for initializer value expression `uninint`
- Added initializer value expression `zeroinit`
- Temporarily removed specific diagnostic codes for semantic analysis


<!---------------------------------->
<a name="v0.0.28.0"></a>
## v0.0.28.0

### Panther
- Added support for named return values
- Added support for `move` expressions
- Improved the API of `ScopeManager::ScopeLevel` to make it nicer and increase performance
- Improved the wordings of some error diagnostics
- Fixed fluid literals not correctly being classified as ephemeral when passed into an `in` parameter


<!---------------------------------->
<a name="v0.0.27.0"></a>
## v0.0.27.0

### Panther
- Added support for function parameters
- Added parameter attribute `#mustLabel`
- Re-added primitive-type `F80`
- *[Experimental]* Added clickable source file locations in diagnostics (only works if terminal supports it) 
- Fixed functions with return types that are from the template instantiation
- Fixed not properly checking for identifier reuse within a template parameter block
- Fixed checking for identifier reuse not including expression template arguments


<!---------------------------------->
<a name="v0.0.26.0"></a>
## v0.0.26.0

### Panther
- Added support for prefix `&` operator (address-of)
- Added support for postfix `.*` operator (dereference)
- Added checking for invalid type qualifiers (read-only pointer above a mutable pointer)
- Fixed `def` variables not always working as ephemeral values
- Fixed tokenization issues with caused by interactions with multiple `&` or `|`


<!---------------------------------->
<a name="v0.0.25.0"></a>
## v0.0.25.0

### Panther
- Added function call expressions
- Added checking for discarding of function return values
- Added support for the discard statement
- Fixed LLVM IR not having readable register names


<!---------------------------------->
<a name="v0.0.24.0"></a>
## v0.0.24.0
Added the ability to run compiled Panther code

### Panther
- Added support for return values
- Added support for functions with single-value, unnamed returns
- Added function attribute `#entry` 
- Added Panther runtime generation
- Fixed LLVM IR functions not having the correct return type

### pthr
- Added build target `Run`
- Added Panther runtime generation to the `LLVMIR` build target


<!---------------------------------->
<a name="v0.0.23.0"></a>
## v0.0.23.0

### Panther
- Added support for return statements
- Added tokenizing and parsing of return statements for multiple returns


<!---------------------------------->
<a name="v0.0.22.0"></a>
## v0.0.22.0

### Panther
- Added support for variables to be used as consteval values
- Added support for assignment expressions
- Added support for `copy` expressions
- Fixed fatal error when encountering an invalid global statement
- Fatal diagnostics now always emit whether hit max errors or not. Additionally, no more errors should be emitted after it
- Fixed diagnostic "Cannot get a consteval value from a variable that isn't def" not giving the correct source location


<!---------------------------------->
<a name="v0.0.21.0"></a>
## v0.0.21.0

### Panther
- Added `const` variables
- Added intrinsic function `@import`
	- hacked in at the moment, so no checking of parameters
- Added the function attribute `pub`
- Allowed functions to have attributes
- Fixed fluid literals not being converted into ephemeral values properly
- Improved source code location in diagnostics for accessor operators
- Improved readability of type mismatch diagnostic


<!---------------------------------->
<a name="v0.0.20.0"></a>
## v0.0.20.0

### Panther
- Added templated function with value parameters


<!---------------------------------->
<a name="v0.0.19.0"></a>
## v0.0.19.0

### Panther
- Added templated function with `Type` parameters
- Fixed issue where no statements were analyzed after a function call (in semantic analysis)
- Fixed local variables declared before a locally-declared function were accepted as part of the scope
- Fixed identifiers `I`, `U`, and `UI` causing fatal errors tokenizer

### pthr
- Added build target `LLVMIR`


<!---------------------------------->
<a name="v0.0.18.0"></a>
## v0.0.18.0

### Panther
- Added function call statements
- Added variable expressions

### PCIT_core
- Fixed `Optional` sometimes not selecting a constructor as expected


<!---------------------------------->
<a name="v0.0.17.0"></a>
## v0.0.17.0

### Panther
- Added variable declarations
- Added the concept of fluid literals
	- literal ints can become any integral type
	- literal floats can become any float type
- Removed primitive-type `F80`


<!---------------------------------->
<a name="v0.0.16.0"></a>
## v0.0.16.0
Added LLVM to the build

### Panther
- Added compiling to LLVMIR
- Temporarily disallowed functions with that return anything other than `Void`

### pthr
- Added `PrintLLVMIR` build target

### PCIT_core
- Added `IterRange`



<!---------------------------------->
<a name="v0.0.15.0"></a>
## v0.0.15.0

### Panther
- Added support for declaration of functions inside functions
- Added more support for the `mayRecover` config option

### PCIT_core
- Added `UniqueID` and `UniqueComparableID`


<!---------------------------------->
<a name="v0.0.14.2"></a>
## v0.0.14.2

### Panther
- Added detection of valid statements within functions
- Added `mayRecover` option to `Context::Context`
	- if `true`, can continue semantic analysis on that file if encountered a recoverable error (won't exceed `maxErrors`)


<!---------------------------------->
<a name="v0.0.14.1"></a>
## v0.0.14.1

### Panther
- Added function return type checking
- Added functions with multiple returns
- Changed max tokens per source file to 2^32-2 (from 2^32-1)
- Fixed fatal error doing semantic analysis when multi-threaded

### PCIT_core
- Added the `Optional` interface
	- simple way to overload `std::optional` for user-types


<!---------------------------------->
<a name="v0.0.14.0"></a>
## v0.0.14.0

### Panther
- Added checking of supported statements in semantic analysis
- Added checking of function re-definition
- Added the BF16 type ("brain" floating point - 7-bit significand)
- Fixed fatal errors caused by diagnostics with infos
- Fixed end of file checking for tokenization of operators and identifiers
- Fixed unstable behavior with function parameters in the AST
- Changed indentation level of diagnostic infos in the default diagnostic callback


<!---------------------------------->
<a name="v0.0.13.0"></a>
## v0.0.13.0

### Panther
- Added basic semantic analysis (checking of valid global statements)

### PCIT_core
- Added fatal diagnostics with source locations (`DiagnosticImpl::createFatalMessage`)


<!---------------------------------->
<a name="v0.0.12.1"></a>
## v0.0.12.1

### Panther
- Fixed string and character literal tokens sometimes pointing to garbage/invalid strings


<!---------------------------------->
<a name="v0.0.12.0"></a>
## v0.0.12.0

### Panther
- Added `def` variable declaration
- Added `alias` declarations


<!---------------------------------->
<a name="v0.0.11.0"></a>
## v0.0.11.0

### Panther
- Separated Tokens and Token locations (more data-oriented)
- Fixed string and character literal tokens pointing to garbage/invalid strings
- Added checking if a source location is too big (max lines / column number is 2^32-1)


<!---------------------------------->
<a name="v0.0.10.3"></a>
## v0.0.10.3

### Panther
- Added checking for valid characters


<!---------------------------------->
<a name="v0.0.10.2"></a>
## v0.0.10.2

### Panther
- Removed type expressions (except after an `as` operator)
- Improved diagnostic for cases like `foo as SomeOptionalAlias.?`
- Improved diagnostic for cases like `foo as Int?.?`
- Improved the performance of the Parser
- Fixed typo in Parser diagnostic "Expected value after [=] in variable declaration, ..."


<!---------------------------------->
<a name="v0.0.10.1"></a>
## v0.0.10.1
- Fixed various compile errors caused by update to MSVC
- Minor tweaks to coding style


<!---------------------------------->
<a name="v0.0.10.0"></a>
## v0.0.10.0

### Panther
- Added templated functions
- Added templated expressions
- Added requirement that expression blocks must have labels
- Added requirement that statement scope blocks must not have labels
- Fixed parser incorrectly detecting statement scope blocks as statement expressions

### pthr
- Fixed some AST printing formatting issues


<!---------------------------------->
<a name="v0.0.9.1"></a>
## v0.0.9.1

### Panther
- Removed unnamed (`___`)
	- It may come back at some point, but it's being considered if it would lead to bad practices


<!---------------------------------->
<a name="v0.0.9.0"></a>
## v0.0.9.0

### Panther
- Added scoped statement blocks
- Added statement block labels
- Added block statements (essentially immediately invoked lambda expressions)
- Added attributes (for variables, functions, and function parameters)
- Added function multiple / named returns
- Added discard and unnamed assignment
- Added multiple assignment


<!---------------------------------->
<a name="v0.0.8.0"></a>
## v0.0.8.0

### Panther
- Improved performance and greatly reduced memory utilization of tokenization
- Added function calls
- Added types: 
	`This`
	- `Int`
	- `ISize`
	- arbitrary bit-width integers (example: `I12`)
	- `UInt`
	- `USize`
	- arbitrary bit-width unsigned integers (example: `UI12`)
	- `F16`
	- `F32`
	- `F64`
	- `F80`
	- `F128`
	- `Byte`
	- `Bool`
	- `Char`
	- `RawPtr`
	- `CShort`
	- `CUShort`
	- `CInt`
	- `CUInt`
	- `CLong`
	- `CULong`
	- `CLongLong`
	- `CULongLong`
	- `CLongDouble`
- Added keyword `this`
- Fixed tokenizer continuing even if an error occurred in the file
- Fixed fatal error when using non-base-10 floating-point literals


<!---------------------------------->
<a name="v0.0.7.0"></a>
## v0.0.7.0

### Panther
- Added type qualifiers:
	- `*`
	- `*|` (read-only pointer)
	- `?` (optional)
	- `*?` (optional pointer)
	- `*|?` (optional read-only pointer)
- Added accessor operators:
	- `.`
	- `.*` (dereference)
	- `.?` (unwrap)
- Added assignment statements
- Added assignment operators:
	- `+=`
	- `+@=`
	- `+|=`
	- `-=`
	- `-@=`
	- `-|=`
	- `*=`
	- `*@=`
	- `*|=`
	- `/=`
	- `%=`
	- `<<=`
	- `<<|=`
	- `>>=`
	- `&=`
	- `|=`
	- `^=`
- Added parsing of intrinsics
- Changed prefix operator `addr` to prefix operator `&`


<!---------------------------------->
<a name="v0.0.6.0"></a>
## v0.0.6.0

### Panther
- Added keyword `uninit`
- Added built-in-types:
	- `Type`
	- `Bool`
- Added prefix operators:
	- `copy`
	- `addr`
	- `move`
	- `-`
	- `!`
	- `~`
- Added arithmetic infix operators:
	- `+`
	- `+@` (wrapping addition)
	- `+|` (saturating addition)
	- `-`
	- `-@` (wrapping subtraction)
	- `-|` (saturating subtraction)
	- `*`
	- `*@` (wrapping multiplication)
	- `*|` (saturating multiplication)
	- `/`
	- `%`
- Added comparative infix operators:
	- `==`
	- `!=`
	- `<`
	- `<=`
	- `>`
	- `>=`
- Added logical infix operators:
	- `&&`
	- `||`
- Added bitwise infix operators:
	- `<<`
	- `<<|` (saturating shift left)
	- `>>`
	- `&`
	- `|`
	- `^`
- Added the `as` infix operator
- Fixed tokenizing of boolean literals
- Added guarantee that memory addresses of `Source`s remain stable
- Added checking that file doesn't have too many tokens
- Improved printing of version in verbose mode to include the build config if not in `ReleaseDist`


<!---------------------------------->
<a name="v0.0.5.0"></a>
## v0.0.5.0

### Panther
- Added basic parsing of function declarations
- Made `AST::Node` and `AST::NodeOptional` trivially copyable

### pthr
- Added `max_num_errors` to config

### Misc
- Fixed links in [contributing policy](https://github.com/PCIT-Project/PCIT-CPP/blob/main/CONTRIBUTING.md) and [security policy](https://github.com/PCIT-Project/PCIT-CPP/blob/main/SECURITY.md) to point to the correct headings


<!---------------------------------->
<a name="v0.0.4.0"></a>
## v0.0.4.0

### Panther
- Added parsing
	- variable declarations
	- `Void` and `Int` types
	- Literal expressions
	- Identifier expressions

### pthr
- Added `PrintAST` build target

### Misc
- Added [contributing policy](https://github.com/PCIT-Project/PCIT-CPP/blob/main/CONTRIBUTING.md), [code of conduct](https://github.com/PCIT-Project/PCIT-CPP/blob/main/CODE_OF_CONDUCT.md), and [security policy](https://github.com/PCIT-Project/PCIT-CPP/blob/main/SECURITY.md).


<!---------------------------------->
<a name="v0.0.3.0"></a>
## v0.0.3.0
Added Tokenization and improved diagnostics

### Panther
- Added `Token` and `TokenBuffer`
- Added tokenization
- Fixed fatal error when multiple worker threads reported an error at the same time
- Added pointing to source code in diagnostics

### pthr
- Added build targets to config


<!---------------------------------->
<a name="v0.0.2.0"></a>
## v0.0.2.0
Setup the threading system for Panther `Context`. Allows for both single-threading and multi-threading

### Panther
- Added a number of functions to `Context` related to the threading and tasks
- Added `Context::loadFiles()`

### pthr
- Setup basic runtime config settings

### Misc
- Added the testing directory


<!---------------------------------->
<a name="v0.0.1.0"></a>
## v0.0.1.0
Setting up basic frameworks

### Panther
- Added `Context`
- Added `Source`
- Added `SourceManager`
- Added diagnostics

### PCIT_core
- Added `DiagnosticImpl`
- Added `Printer`
- Added `UniqueID` and `UniqueComparableID`


<!---------------------------------->
<a name="v0.0.0.0"></a>
## v0.0.0.0
- Initial commit
- Setup build system for Evo, Panther, and pthr