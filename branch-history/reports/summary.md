| seq | commit | non-test +/- | test +/- | files | depends |
|-----|--------|--------------|----------|-------|---------|
| 110 | 0110-analyzer-bit-negation-instantiation | +9/-0 | +0/-0 | 1 | -- |
| 120 | 0120-constexpr-vbase-lifetime | +0/-0 | +94/-0 | 1 | -- |
| 130 | 0130-explicit-inst-pack-cv | +0/-0 | +31/-0 | 1 | -- |
| 140 | 0140-constexpr-address-before-ctor | +0/-0 | +93/-0 | 1 | -- |
| 150 | 0150-this-in-xobj-declaration | +0/-0 | +52/-0 | 1 | -- |
| 160 | 0160-constexpr-heap-object-lifetime | +80/-0 | +219/-0 | 6 | -- |
| 170 | 0170-postcondition-undeduced-result-ice | +36/-1 | +131/-0 | 2 | -- |
| 180 | 0180-libstdcxx-contracts-cxxmin | +16/-6 | +0/-0 | 2 | -- |
| 190 | 0190-ubsan-null-ptrmem-object | +24/-0 | +15/-0 | 4 | -- |
| 200 | 0200-block-scope-first-decl-contract | +8/-0 | +43/-0 | 3 | -- |
| 210 | 0210-pch-contract-semantic | +5/-0 | +21/-0 | 3 | -- |
| 220 | 0220-ctor-pre-qualified-member | +29/-0 | +20/-0 | 2 | -- |
| 230 | 0230-module-template-contracts | +10/-8 | +45/-0 | 3 | -- |
| 240 | 0240-contract-explicit-copy-capture | +13/-0 | +35/-0 | 2 | -- |
| 260 | 0260-friend-contract-class-scope | +14/-6 | +30/-0 | 3 | -- |
| 270 | 0270-stmt-expr-local-lambda-contract | +52/-3 | +149/-0 | 6 | -- |
| 275 | 0275-client-check-predicate-temporary | +58/-1 | +169/-0 | 6 | 0270-stmt-expr-local-lambda-contract |
| 280 | 0280-generic-lambda-pre-capture | +14/-0 | +75/-0 | 2 | -- |
| 290 | 0290-lambda-conv-op-function-context | +8/-0 | +176/-0 | 4 | -- |
| 300 | 0300-typeid-polymorphic-capture | +0/-0 | +40/-0 | 1 | -- |
| 330 | 0330-contract-predicate-unexpanded-pack | +5/-0 | +31/-0 | 2 | -- |
| 340 | 0340-pch-contract-tables | +33/-5 | +189/-0 | 5 | -- |
| 360 | 0360-inherited-contract-test-tidying | +0/-0 | +72/-73 | 37 | -- |
| 370 | 0370-noexcept-array-filler | +30/-0 | +31/-0 | 4 | -- |
| 380 | 0380-noexcept-delete-null | +0/-0 | +26/-0 | 1 | -- |
| 390 | 0390-source-text-blank-line | +7/-7 | +83/-0 | 2 | -- |
| 400 | 0400-ubsan-vptr-reference-downcast | +16/-9 | +51/-0 | 2 | -- |
| 410 | 0410-constexpr-stock-watch-tests | +0/-0 | +1031/-0 | 42 | -- |
| 415 | 0415-ipa-pta-interposable-callee | +36/-9 | +86/-3 | 7 | -- |
| 420 | 0420-refinable-body | +232/-68 | +434/-0 | 39 | 0415-ipa-pta-interposable-callee |
| 430 | 0430-refinable-body-contracts | +44/-85 | +446/-0 | 19 | 0420-refinable-body |
| 440 | 0440-sanitizer-prefix-map | +32/-9 | +135/-0 | 10 | -- |
| 450 | 0450-modules-exp-multi-cmi-cleanup | +0/-0 | +4/-1 | 1 | -- |
| 460 | 0460-module-using-directive-tests | +0/-0 | +78/-0 | 4 | -- |
| 470 | 0470-prefix-map-file-tests | +0/-0 | +64/-0 | 6 | -- |
| 480 | 0480-json-string-nul | +17/-1 | +0/-0 | 1 | -- |
| 490 | 0490-optimize-attribute-alignment-watch | +0/-0 | +34/-0 | 1 | -- |
| 500 | 0500-assume-address-non-decl-base | +0/-0 | +66/-0 | 2 | -- |
| 510 | 0510-trivial-abi-arg-destroyed-twice-watch | +0/-0 | +34/-0 | 1 | -- |
| 1000 | 1000-p2900-fixes | +187/-52 | +0/-0 | 3 | -- |
| 1010 | 1010-constexpr-named-result | +37/-0 | +184/-0 | 3 | -- |
| 1020 | 1020-constexpr-side-effect | +156/-11 | +834/-3 | 8 | -- |
| 1025 | 1025-contract-discardable-evaluation | +42/-0 | +172/-0 | 5 | -- |
| 1030 | 1030-constexpr-repeat-call | +0/-0 | +276/-0 | 1 | 1020-constexpr-side-effect |
| 1040 | 1040-pack-reference-constify | +36/-1 | +110/-0 | 2 | -- |
| 1050 | 1050-predicate-lambda-constify | +127/-9 | +297/-4 | 12 | -- |
| 1060 | 1060-postcondition-odr-use | +392/-30 | +434/-0 | 14 | 1050-predicate-lambda-constify |
| 1070 | 1070-lambda-capture-constify | +157/-3 | +284/-0 | 8 | 1050-predicate-lambda-constify |
| 1080 | 1080-coroutine-postcondition-param | +52/-0 | +210/-0 | 6 | 1060-postcondition-odr-use |
| 1090 | 1090-contract-on-deleted-or-defaulted | +54/-1 | +61/-5 | 11 | -- |
| 1100 | 1100-postcondition-const-across-redeclarations | +210/-21 | +311/-0 | 6 | 1060-postcondition-odr-use |
| 1110 | 1110-postcondition-pack-resubstitution | +55/-0 | +197/-0 | 3 | -- |
| 1120 | 1120-outlined-checks-by-reference | +140/-19 | +104/-3 | 4 | -- |
| 1130 | 1130-result-binding-one-object | +148/-0 | +510/-5 | 6 | -- |
| 1140 | 1140-retval-destroyed-on-unwind | +213/-12 | +604/-0 | 7 | 1130-result-binding-one-object |
| 1160 | 1160-lambda-in-postcondition-result-name | +22/-1 | +139/-0 | 3 | -- |
| 1170 | 1170-result-name-introducer | +86/-16 | +124/-0 | 4 | -- |
| 1180 | 1180-lambda-this-capture-remap | +11/-0 | +148/-0 | 2 | -- |
| 1190 | 1190-lambda-capture-in-predicate | +45/-3 | +176/-0 | 3 | 1070-lambda-capture-constify |
| 1200 | 1200-xobj-member-in-predicate | +75/-5 | +293/-0 | 4 | -- |
| 1220 | 1220-noexcept-body-wrapper-detected | +0/-0 | +40/-0 | 1 | -- |
| 1230 | 1230-lambda-capture-bind-through-statement-list | +0/-0 | +119/-0 | 1 | -- |
| 1235 | 1235-qualified-static-member-constify | +14/-0 | +30/-0 | 3 | 1050-predicate-lambda-constify |
| 1240 | 1240-contract-specifier-at-declarator-position | +702/-40 | +267/-3 | 9 | -- |
| 1250 | 1250-contract-on-non-function-declarator | +124/-0 | +352/-0 | 6 | 1240-contract-specifier-at-declarator-position |
| 1260 | 1260-outlined-lambda-capture-proxy | +47/-1 | +82/-0 | 5 | -- |
| 1270 | 1270-contract-only-capture-detection | +81/-7 | +168/-0 | 7 | -- |
| 1290 | 1290-lambda-in-declaration-contract | +37/-3 | +436/-0 | 13 | -- |
| 1300 | 1300-explicit-specialization-contracts | +119/-9 | +352/-114 | 13 | -- |
| 1310 | 1310-contract-comment-from-expression | +26/-0 | +33/-0 | 5 | -- |
| 1350 | 1350-contract-this-pointer-to-const | +95/-1 | +0/-0 | 6 | -- |
| 1360 | 1360-contract-only-capture-after-pruning | +79/-21 | +171/-0 | 6 | -- |
| 1370 | 1370-nested-copy-capture-in-predicate | +20/-0 | +41/-0 | 2 | -- |
| 1380 | 1380-await-in-predicate | +41/-0 | +42/-0 | 2 | -- |
| 1390 | 1390-pre-post-extension-spellings | +11/-0 | +93/-0 | 3 | -- |
| 1400 | 1400-contract-comment-macro | +452/-9 | +212/-0 | 7 | -- |
| 1410 | 1410-p2900-language-rules | +77/-0 | +308/-19 | 34 | -- |
| 1420 | 1420-p2900-constexpr-violation-rules | +82/-4 | +192/-1 | 9 | -- |
| 1430 | 1430-cdtor-check-subobject-cleanups | +85/-11 | +156/-0 | 5 | -- |
| 1440 | 1440-module-keyed-contract-lambda | +14/-4 | +31/-0 | 4 | -- |
| 1450 | 1450-deduced-result-templated-predicate | +168/-9 | +113/-0 | 8 | -- |
| 1460 | 1460-contract-lambda-mangling | +330/-15 | +808/-0 | 35 | -- |
| 1500 | 1500-p4451 | +527/-1 | +1052/-0 | 47 | 0180-libstdcxx-contracts-cxxmin, 1240-contract-specifier-at-declarator-position |
| 1900 | 1900-p2900-expanded-test-coverage | +0/-0 | +5019/-26 | 122 | -- |
| 2000 | 2000-refactoring | +0/-11 | +0/-0 | 1 | -- |
| 2020 | 2020-defarg-cache-mode | +17/-4 | +0/-0 | 1 | -- |
| 2030 | 2030-diagnostic-message-parser | +73/-32 | +0/-0 | 1 | -- |
| 2200 | 2200-libcontracts | +19878/-538 | +471/-0 | 60 | -- |
| 2400 | 2400-p3595 | +4244/-125 | +4516/-1 | 233 | -- |
| 2600 | 2600-source-location-machinery | +111/-131 | +32/-0 | 3 | 2200-libcontracts |
| 2900 | 2900-umbrella-option | +20/-0 | +58/-0 | 7 | -- |
| 3000 | 3000-p3097 | +221/-20 | +5045/-2 | 116 | -- |
| 3300 | 3300-p3290 | +440/-2 | +892/-0 | 43 | -- |
| 3600 | 3600-p3099 | +155/-2 | +666/-0 | 31 | -- |
| 3610 | 3610-constexpr-contract-evaluation | +682/-117 | +67507/-4 | 101 | 1020-constexpr-side-effect, 2400-p3595, 3600-p3099 |
| 4000 | 4000-p3098 | +2219/-78 | +3560/-0 | 108 | -- |
| 4010 | 4010-p3097-p3098-combined | +0/-0 | +1320/-0 | 7 | 3000-p3097, 4000-p3098 |
| 4020 | 4020-instantiate-on-use | +91/-0 | +146/-0 | 5 | 2400-p3595, 3000-p3097, 4000-p3098 |
| 4200 | 4200-p3400-core | +2120/-48 | +4215/-0 | 101 | -- |
| 4220 | 4220-p3400-facet-compute-semantic | +119/-0 | +468/-0 | 11 | 4200-p3400-core |
| 4230 | 4230-p3400-facet-allowed-semantics | +159/-0 | +805/-0 | 19 | 4200-p3400-core, 4220-p3400-facet-compute-semantic, 3000-p3097, 0430-refinable-body-contracts |
| 4240 | 4240-p3400-facet-identification | +479/-0 | +2002/-0 | 24 | 4200-p3400-core |
| 4250 | 4250-p3400-facet-string-transforms | +124/-0 | +504/-0 | 7 | 4200-p3400-core |
| 4260 | 4260-p3400-facet-local-violation-handler | +98/-41 | +926/-0 | 13 | 4200-p3400-core |
| 4270 | 4270-p3400-bypass-rethrowing-local-handler | +835/-1 | +1183/-0 | 20 | 4200-p3400-core, 4260-p3400-facet-local-violation-handler |
| 4280 | 4280-p3400-facet-queryable | +79/-4 | +603/-0 | 9 | 4200-p3400-core, 4260-p3400-facet-local-violation-handler |
| 4285 | 4285-p4451-under-p3400 | +0/-0 | +1661/-0 | 64 | 1500-p4451, 2400-p3595, 3000-p3097, 4200-p3400-core, 4230-p3400-facet-allowed-semantics |
| 4600 | 4600-p4283 | +173/-2 | +1135/-0 | 38 | -- |
| 4620 | 4620-contract-extension-fields | +219/-18 | +74/-0 | 4 | 1000-p2900-fixes, 3000-p3097, 3600-p3099, 4000-p3098, 4200-p3400-core, 4600-p4283 |
| 4630 | 4630-label-and-requires-parsing | +315/-0 | +0/-0 | 1 | 1240-contract-specifier-at-declarator-position, 4200-p3400-core, 4600-p4283 |
| 4640 | 4640-contract-substitution-plumbing | +463/-30 | +934/-0 | 14 | 1000-p2900-fixes, 4000-p3098, 4200-p3400-core, 4600-p4283 |
| 4650 | 4650-reentrancy-everything | +0/-0 | +126/-0 | 1 | 3000-p3097, 3600-p3099, 4000-p3098, 4200-p3400-core, 4600-p4283, 4620-contract-extension-fields, 4630-label-and-requires-parsing, 4640-contract-substitution-plumbing |
| 4660 | 4660-p4451-run | +0/-0 | +147/-0 | 10 | 1500-p4451, 2400-p3595, 3000-p3097, 3600-p3099, 4000-p3098, 4285-p4451-under-p3400, 4600-p4283 |
| 4800 | 4800-p4298 | +172/-2 | +1959/-0 | 62 | -- |
| 4810 | 4810-libstdcxx-is-nonthrowing-test | +0/-0 | +20/-0 | 1 | 4200-p3400-core, 4800-p4298 |
| 4900 | 4900-p4405 | +1807/-7 | +1897/-0 | 74 | -- |
| 4910 | 4910-p4405-fold | +246/-0 | +622/-0 | 28 | 4900-p4405 |
| 4920 | 4920-p4405-shadow | +5522/-46 | +6016/-0 | 163 | 4910-p4405-fold, 0420-refinable-body |
| 4930 | 4930-p4405-analysis | +1903/-10 | +13647/-0 | 187 | 4920-p4405-shadow |
| 4940 | 4940-p4405-override | +1219/-3 | +2101/-0 | 49 | 4930-p4405-analysis |
| 4950 | 4950-p4405-prove-optimize | +111/-0 | +2605/-0 | 71 | 4940-p4405-override |
| 5000 | 5000-p4299 | +1840/-13 | +4134/-0 | 144 | 0420-refinable-body |
| 5090 | 5090-ignore-copy-facts-watch-tests | +0/-0 | +521/-0 | 20 | 2400-p3595, 5000-p4299 |
| 5200 | 5200-p4301 | +64/-0 | +214/-0 | 17 | -- |
| 5210 | 5210-libstdcxx-contracts-ftm-test | +0/-0 | +44/-0 | 1 | 3300-p3290, 3600-p3099, 4200-p3400-core, 5200-p4301 |
| 6000 | 6000-p3100-core | +1922/-21 | +2076/-1 | 148 | -- |
| 6010 | 6010-p3100-assume-codegen | +65/-0 | +248/-0 | 9 | 6000-p3100-core |
| 6030 | 6030-p3100-ubsan-runtime | +365/-1 | +340/-1 | 14 | 6000-p3100-core |
| 6040 | 6040-p3100-asan-runtime | +369/-13 | +1150/-0 | 25 | 6000-p3100-core, 6030-p3100-ubsan-runtime |
| 6050 | 6050-p3100-tsan-runtime | +138/-0 | +395/-0 | 11 | 6000-p3100-core, 6030-p3100-ubsan-runtime |
| 6100 | 6100-p3100-check-vptr | +12/-0 | +854/-0 | 24 | 6000-p3100-core, 6030-p3100-ubsan-runtime |
| 6110 | 6110-p3100-check-null-and-alignment | +4041/-64 | +14816/-0 | 401 | 6000-p3100-core, 6030-p3100-ubsan-runtime |
| 6120 | 6120-p3100-check-object-size | +0/-0 | +80/-0 | 3 | 6000-p3100-core, 6030-p3100-ubsan-runtime |
| 6130 | 6130-p3100-check-nonnull-attribute | +0/-0 | +119/-0 | 4 | 6000-p3100-core, 6030-p3100-ubsan-runtime |
| 6140 | 6140-p3100-check-returns-nonnull-attribute | +0/-0 | +86/-0 | 3 | 6000-p3100-core, 6030-p3100-ubsan-runtime |
| 6150 | 6150-p3100-check-pointer-overflow | +1/-0 | +136/-0 | 6 | 6000-p3100-core, 6030-p3100-ubsan-runtime |
| 6170 | 6170-p3100-check-shift | +38/-0 | +223/-0 | 15 | 6000-p3100-core, 6030-p3100-ubsan-runtime |
| 6180 | 6180-p3100-check-integer-divide | +164/-6 | +935/-0 | 49 | 6000-p3100-core, 6030-p3100-ubsan-runtime, 6170-p3100-check-shift |
| 6190 | 6190-p3100-check-signed-integer-overflow | +175/-11 | +245/-0 | 18 | 6000-p3100-core, 6030-p3100-ubsan-runtime, 6110-p3100-check-null-and-alignment |
| 6200 | 6200-p3100-check-invalid-value | +192/-0 | +791/-0 | 30 | 6000-p3100-core, 6030-p3100-ubsan-runtime, 6110-p3100-check-null-and-alignment |
| 6210 | 6210-p3100-check-float-cast-overflow | +52/-6 | +279/-0 | 18 | 6000-p3100-core, 6030-p3100-ubsan-runtime |
| 6220 | 6220-p3100-check-bounds | +271/-7 | +897/-0 | 40 | 6000-p3100-core, 6030-p3100-ubsan-runtime |
| 6230 | 6230-p3100-check-flow-off | +232/-31 | +712/-0 | 36 | 6000-p3100-core, 6030-p3100-ubsan-runtime |
| 6240 | 6240-p3100-check-unreachable | +1/-0 | +29/-0 | 2 | 6000-p3100-core, 6030-p3100-ubsan-runtime |
| 6250 | 6250-p3100-check-vla-bound | +1/-0 | +29/-0 | 2 | 6000-p3100-core, 6030-p3100-ubsan-runtime |
| 6260 | 6260-p3100-check-builtin | +1/-0 | +29/-0 | 2 | 6000-p3100-core, 6030-p3100-ubsan-runtime |
| 6270 | 6270-p3100-check-float-divide-by-zero | +1/-0 | +140/-0 | 4 | 6000-p3100-core, 6030-p3100-ubsan-runtime |
| 6300 | 6300-p3100-check-pure-virtual | +187/-6 | +855/-0 | 33 | 6000-p3100-core |
| 6310 | 6310-p3100-check-enum-cast | +137/-2 | +370/-0 | 23 | 6000-p3100-core, 6210-p3100-check-float-cast-overflow |
| 6320 | 6320-p3100-check-coroutine-flow-off | +84/-0 | +176/-0 | 11 | 6000-p3100-core, 6230-p3100-check-flow-off |
| 6330 | 6330-p3100-check-assume-attribute | +156/-3 | +556/-0 | 28 | 6000-p3100-core |
| 6340 | 6340-p3100-check-pointer-arithmetic | +499/-2 | +886/-0 | 37 | 6000-p3100-core, 6220-p3100-check-bounds |
| 6350 | 6350-p3100-check-null-member-pointer | +118/-4 | +524/-0 | 24 | 6000-p3100-core |
| 6360 | 6360-p3100-check-placement-new-null | +37/-0 | +269/-0 | 13 | 6350-p3100-check-null-member-pointer |
| 6370 | 6370-p3100-check-placement-new-alignment | +53/-0 | +476/-0 | 20 | 6110-p3100-check-null-and-alignment, 6360-p3100-check-placement-new-null |
| 6380 | 6380-p3100-check-noreturn | +70/-0 | +330/-0 | 16 | 6000-p3100-core |
| 6390 | 6390-p3100-check-handler-member | +125/-1 | +359/-0 | 15 | 6000-p3100-core |
| 6400 | 6400-p3100-check-base-init-mem-fun | +131/-1 | +482/-0 | 23 | 6390-p3100-check-handler-member |
| 6410 | 6410-p3100-check-assign-overlap | +189/-0 | +516/-0 | 18 | 6000-p3100-core |
| 6420 | 6420-p3100-handler-checks-clobber | +243/-3 | +563/-0 | 21 | 6110-p3100-check-null-and-alignment, 6220-p3100-check-bounds |
| 6900 | 6900-cross-paper-options | +250/-5 | +1605/-0 | 101 | 2900-umbrella-option, 1020-constexpr-side-effect, 2400-p3595, 3000-p3097, 3300-p3290, 3600-p3099, 4000-p3098, 4200-p3400-core, 4600-p4283, 4800-p4298, 4900-p4405, 5000-p4299, 5200-p4301, 1500-p4451, 6000-p3100-core |
| 6910 | 6910-p4451-callerside-later | +0/-0 | +116/-0 | 4 | 1500-p4451, 2400-p3595, 4285-p4451-under-p3400, 4800-p4298, 4900-p4405, 6000-p3100-core |
| 6950 | 6950-libstdcxx-contracts-ftm-below-cxx26 | +0/-0 | +179/-0 | 3 | 0180-libstdcxx-contracts-cxxmin, 3300-p3290, 3600-p3099, 4200-p3400-core, 5200-p4301, 6000-p3100-core |
| 6960 | 6960-contracts-testsuite-readme | +0/-0 | +96/-0 | 1 | 6900-cross-paper-options |
| 6970 | 6970-refinable-body-fork-tests | +0/-0 | +902/-0 | 22 | 0430-refinable-body-contracts, 2400-p3595, 3000-p3097, 4230-p3400-facet-allowed-semantics, 4800-p4298, 6000-p3100-core |
| 6975 | 6975-p2900-tests-under-p3850 | +0/-0 | +356/-0 | 5 | 2900-umbrella-option |
| 6980 | 6980-caller-side-unwrapped-watch-test | +0/-0 | +94/-0 | 4 | 0430-refinable-body-contracts, 2400-p3595 |
| 6990 | 6990-contract-violation-information | +101/-0 | +1001/-0 | 36 | 1310-contract-comment-from-expression, 2200-libcontracts, 2400-p3595, 3300-p3290, 3600-p3099, 4200-p3400-core, 5000-p4299, 6000-p3100-core |
| 9900 | 9900-fork-metadata | +40690/-0 | +0/-0 | 546 | -- |
| 9999 | 9999-unknown | +0/-0 | +0/-0 | 0 | -- |
