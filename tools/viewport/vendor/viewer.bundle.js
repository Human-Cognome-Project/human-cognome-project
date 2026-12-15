(()=>{var ax=Object.create;var jp=Object.defineProperty;var cx=Object.getOwnPropertyDescriptor;var lx=Object.getOwnPropertyNames;var ux=Object.getPrototypeOf,hx=Object.prototype.hasOwnProperty;var ne=(n,e)=>()=>(e||n((e={exports:{}}).exports,e),e.exports);var dx=(n,e,t,i)=>{if(e&&typeof e=="object"||typeof e=="function")for(let r of lx(e))!hx.call(n,r)&&r!==t&&jp(n,r,{get:()=>e[r],enumerable:!(i=cx(e,r))||i.enumerable});return n};var fx=(n,e,t)=>(t=n!=null?ax(ux(n)):{},dx(e||!n||!n.__esModule?jp(t,"default",{value:n,enumerable:!0}):t,n));var la=ne(st=>{"use strict";Object.defineProperty(st,"__esModule",{value:!0});st.regexpCode=st.getEsmExportName=st.getProperty=st.safeStringify=st.stringify=st.strConcat=st.addCodeArg=st.str=st._=st.nil=st._Code=st.Name=st.IDENTIFIER=st._CodeOrName=void 0;var aa=class{};st._CodeOrName=aa;st.IDENTIFIER=/^[a-z$_][a-z$_0-9]*$/i;var qr=class extends aa{constructor(e){if(super(),!st.IDENTIFIER.test(e))throw new Error("CodeGen: name must be a valid identifier");this.str=e}toString(){return this.str}emptyStr(){return!1}get names(){return{[this.str]:1}}};st.Name=qr;var $n=class extends aa{constructor(e){super(),this._items=typeof e=="string"?[e]:e}toString(){return this.str}emptyStr(){if(this._items.length>1)return!1;let e=this._items[0];return e===""||e==='""'}get str(){var e;return(e=this._str)!==null&&e!==void 0?e:this._str=this._items.reduce((t,i)=>`${t}${i}`,"")}get names(){var e;return(e=this._names)!==null&&e!==void 0?e:this._names=this._items.reduce((t,i)=>(i instanceof qr&&(t[i.str]=(t[i.str]||0)+1),t),{})}};st._Code=$n;st.nil=new $n("");function qg(n,...e){let t=[n[0]],i=0;for(;i<e.length;)md(t,e[i]),t.push(n[++i]);return new $n(t)}st._=qg;var pd=new $n("+");function Xg(n,...e){let t=[ca(n[0])],i=0;for(;i<e.length;)t.push(pd),md(t,e[i]),t.push(pd,ca(n[++i]));return Fw(t),new $n(t)}st.str=Xg;function md(n,e){e instanceof $n?n.push(...e._items):e instanceof qr?n.push(e):n.push(zw(e))}st.addCodeArg=md;function Fw(n){let e=1;for(;e<n.length-1;){if(n[e]===pd){let t=kw(n[e-1],n[e+1]);if(t!==void 0){n.splice(e-1,3,t);continue}n[e++]="+"}e++}}function kw(n,e){if(e==='""')return n;if(n==='""')return e;if(typeof n=="string")return e instanceof qr||n[n.length-1]!=='"'?void 0:typeof e!="string"?`${n.slice(0,-1)}${e}"`:e[0]==='"'?n.slice(0,-1)+e.slice(1):void 0;if(typeof e=="string"&&e[0]==='"'&&!(n instanceof qr))return`"${n}${e.slice(1)}`}function Bw(n,e){return e.emptyStr()?n:n.emptyStr()?e:Xg`${n}${e}`}st.strConcat=Bw;function zw(n){return typeof n=="number"||typeof n=="boolean"||n===null?n:ca(Array.isArray(n)?n.join(","):n)}function Vw(n){return new $n(ca(n))}st.stringify=Vw;function ca(n){return JSON.stringify(n).replace(/\u2028/g,"\\u2028").replace(/\u2029/g,"\\u2029")}st.safeStringify=ca;function $w(n){return typeof n=="string"&&st.IDENTIFIER.test(n)?new $n(`.${n}`):qg`[${n}]`}st.getProperty=$w;function Hw(n){if(typeof n=="string"&&st.IDENTIFIER.test(n))return new $n(`${n}`);throw new Error(`CodeGen: invalid export name: ${n}, use explicit $id name mapping`)}st.getEsmExportName=Hw;function Gw(n){return new $n(n.toString())}st.regexpCode=Gw});var yd=ne(bn=>{"use strict";Object.defineProperty(bn,"__esModule",{value:!0});bn.ValueScope=bn.ValueScopeName=bn.Scope=bn.varKinds=bn.UsedValueState=void 0;var xn=la(),gd=class extends Error{constructor(e){super(`CodeGen: "code" for ${e} not defined`),this.value=e.value}},Jl;(function(n){n[n.Started=0]="Started",n[n.Completed=1]="Completed"})(Jl||(bn.UsedValueState=Jl={}));bn.varKinds={const:new xn.Name("const"),let:new xn.Name("let"),var:new xn.Name("var")};var Ql=class{constructor({prefixes:e,parent:t}={}){this._names={},this._prefixes=e,this._parent=t}toName(e){return e instanceof xn.Name?e:this.name(e)}name(e){return new xn.Name(this._newName(e))}_newName(e){let t=this._names[e]||this._nameGroup(e);return`${e}${t.index++}`}_nameGroup(e){var t,i;if(!((i=(t=this._parent)===null||t===void 0?void 0:t._prefixes)===null||i===void 0)&&i.has(e)||this._prefixes&&!this._prefixes.has(e))throw new Error(`CodeGen: prefix "${e}" is not allowed in this scope`);return this._names[e]={prefix:e,index:0}}};bn.Scope=Ql;var eu=class extends xn.Name{constructor(e,t){super(t),this.prefix=e}setValue(e,{property:t,itemIndex:i}){this.value=e,this.scopePath=(0,xn._)`.${new xn.Name(t)}[${i}]`}};bn.ValueScopeName=eu;var Ww=(0,xn._)`\n`,_d=class extends Ql{constructor(e){super(e),this._values={},this._scope=e.scope,this.opts={...e,_n:e.lines?Ww:xn.nil}}get(){return this._scope}name(e){return new eu(e,this._newName(e))}value(e,t){var i;if(t.ref===void 0)throw new Error("CodeGen: ref must be passed in value");let r=this.toName(e),{prefix:s}=r,o=(i=t.key)!==null&&i!==void 0?i:t.ref,a=this._values[s];if(a){let u=a.get(o);if(u)return u}else a=this._values[s]=new Map;a.set(o,r);let c=this._scope[s]||(this._scope[s]=[]),l=c.length;return c[l]=t.ref,r.setValue(t,{property:s,itemIndex:l}),r}getValue(e,t){let i=this._values[e];if(i)return i.get(t)}scopeRefs(e,t=this._values){return this._reduceValues(t,i=>{if(i.scopePath===void 0)throw new Error(`CodeGen: name "${i}" has no value`);return(0,xn._)`${e}${i.scopePath}`})}scopeCode(e=this._values,t,i){return this._reduceValues(e,r=>{if(r.value===void 0)throw new Error(`CodeGen: name "${r}" has no value`);return r.value.code},t,i)}_reduceValues(e,t,i={},r){let s=xn.nil;for(let o in e){let a=e[o];if(!a)continue;let c=i[o]=i[o]||new Map;a.forEach(l=>{if(c.has(l))return;c.set(l,Jl.Started);let u=t(l);if(u){let d=this.opts.es5?bn.varKinds.var:bn.varKinds.const;s=(0,xn._)`${s}${d} ${l} = ${u};${this.opts._n}`}else if(u=r?.(l))s=(0,xn._)`${s}${u}${this.opts._n}`;else throw new gd(l);c.set(l,Jl.Completed)})}return s}};bn.ValueScope=_d});var Ve=ne(qe=>{"use strict";Object.defineProperty(qe,"__esModule",{value:!0});qe.or=qe.and=qe.not=qe.CodeGen=qe.operators=qe.varKinds=qe.ValueScopeName=qe.ValueScope=qe.Scope=qe.Name=qe.regexpCode=qe.stringify=qe.getProperty=qe.nil=qe.strConcat=qe.str=qe._=void 0;var tt=la(),ni=yd(),ur=la();Object.defineProperty(qe,"_",{enumerable:!0,get:function(){return ur._}});Object.defineProperty(qe,"str",{enumerable:!0,get:function(){return ur.str}});Object.defineProperty(qe,"strConcat",{enumerable:!0,get:function(){return ur.strConcat}});Object.defineProperty(qe,"nil",{enumerable:!0,get:function(){return ur.nil}});Object.defineProperty(qe,"getProperty",{enumerable:!0,get:function(){return ur.getProperty}});Object.defineProperty(qe,"stringify",{enumerable:!0,get:function(){return ur.stringify}});Object.defineProperty(qe,"regexpCode",{enumerable:!0,get:function(){return ur.regexpCode}});Object.defineProperty(qe,"Name",{enumerable:!0,get:function(){return ur.Name}});var ru=yd();Object.defineProperty(qe,"Scope",{enumerable:!0,get:function(){return ru.Scope}});Object.defineProperty(qe,"ValueScope",{enumerable:!0,get:function(){return ru.ValueScope}});Object.defineProperty(qe,"ValueScopeName",{enumerable:!0,get:function(){return ru.ValueScopeName}});Object.defineProperty(qe,"varKinds",{enumerable:!0,get:function(){return ru.varKinds}});qe.operators={GT:new tt._Code(">"),GTE:new tt._Code(">="),LT:new tt._Code("<"),LTE:new tt._Code("<="),EQ:new tt._Code("==="),NEQ:new tt._Code("!=="),NOT:new tt._Code("!"),OR:new tt._Code("||"),AND:new tt._Code("&&"),ADD:new tt._Code("+")};var Bi=class{optimizeNodes(){return this}optimizeNames(e,t){return this}},vd=class extends Bi{constructor(e,t,i){super(),this.varKind=e,this.name=t,this.rhs=i}render({es5:e,_n:t}){let i=e?ni.varKinds.var:this.varKind,r=this.rhs===void 0?"":` = ${this.rhs}`;return`${i} ${this.name}${r};`+t}optimizeNames(e,t){if(e[this.name.str])return this.rhs&&(this.rhs=Xs(this.rhs,e,t)),this}get names(){return this.rhs instanceof tt._CodeOrName?this.rhs.names:{}}},tu=class extends Bi{constructor(e,t,i){super(),this.lhs=e,this.rhs=t,this.sideEffects=i}render({_n:e}){return`${this.lhs} = ${this.rhs};`+e}optimizeNames(e,t){if(!(this.lhs instanceof tt.Name&&!e[this.lhs.str]&&!this.sideEffects))return this.rhs=Xs(this.rhs,e,t),this}get names(){let e=this.lhs instanceof tt.Name?{}:{...this.lhs.names};return iu(e,this.rhs)}},xd=class extends tu{constructor(e,t,i,r){super(e,i,r),this.op=t}render({_n:e}){return`${this.lhs} ${this.op}= ${this.rhs};`+e}},bd=class extends Bi{constructor(e){super(),this.label=e,this.names={}}render({_n:e}){return`${this.label}:`+e}},Sd=class extends Bi{constructor(e){super(),this.label=e,this.names={}}render({_n:e}){return`break${this.label?` ${this.label}`:""};`+e}},Md=class extends Bi{constructor(e){super(),this.error=e}render({_n:e}){return`throw ${this.error};`+e}get names(){return this.error.names}},Ed=class extends Bi{constructor(e){super(),this.code=e}render({_n:e}){return`${this.code};`+e}optimizeNodes(){return`${this.code}`?this:void 0}optimizeNames(e,t){return this.code=Xs(this.code,e,t),this}get names(){return this.code instanceof tt._CodeOrName?this.code.names:{}}},ua=class extends Bi{constructor(e=[]){super(),this.nodes=e}render(e){return this.nodes.reduce((t,i)=>t+i.render(e),"")}optimizeNodes(){let{nodes:e}=this,t=e.length;for(;t--;){let i=e[t].optimizeNodes();Array.isArray(i)?e.splice(t,1,...i):i?e[t]=i:e.splice(t,1)}return e.length>0?this:void 0}optimizeNames(e,t){let{nodes:i}=this,r=i.length;for(;r--;){let s=i[r];s.optimizeNames(e,t)||(qw(e,s.names),i.splice(r,1))}return i.length>0?this:void 0}get names(){return this.nodes.reduce((e,t)=>Yr(e,t.names),{})}},zi=class extends ua{render(e){return"{"+e._n+super.render(e)+"}"+e._n}},wd=class extends ua{},qs=class extends zi{};qs.kind="else";var Xr=class n extends zi{constructor(e,t){super(t),this.condition=e}render(e){let t=`if(${this.condition})`+super.render(e);return this.else&&(t+="else "+this.else.render(e)),t}optimizeNodes(){super.optimizeNodes();let e=this.condition;if(e===!0)return this.nodes;let t=this.else;if(t){let i=t.optimizeNodes();t=this.else=Array.isArray(i)?new qs(i):i}if(t)return e===!1?t instanceof n?t:t.nodes:this.nodes.length?this:new n(jg(e),t instanceof n?[t]:t.nodes);if(!(e===!1||!this.nodes.length))return this}optimizeNames(e,t){var i;if(this.else=(i=this.else)===null||i===void 0?void 0:i.optimizeNames(e,t),!!(super.optimizeNames(e,t)||this.else))return this.condition=Xs(this.condition,e,t),this}get names(){let e=super.names;return iu(e,this.condition),this.else&&Yr(e,this.else.names),e}};Xr.kind="if";var jr=class extends zi{};jr.kind="for";var Td=class extends jr{constructor(e){super(),this.iteration=e}render(e){return`for(${this.iteration})`+super.render(e)}optimizeNames(e,t){if(super.optimizeNames(e,t))return this.iteration=Xs(this.iteration,e,t),this}get names(){return Yr(super.names,this.iteration.names)}},Ad=class extends jr{constructor(e,t,i,r){super(),this.varKind=e,this.name=t,this.from=i,this.to=r}render(e){let t=e.es5?ni.varKinds.var:this.varKind,{name:i,from:r,to:s}=this;return`for(${t} ${i}=${r}; ${i}<${s}; ${i}++)`+super.render(e)}get names(){let e=iu(super.names,this.from);return iu(e,this.to)}},nu=class extends jr{constructor(e,t,i,r){super(),this.loop=e,this.varKind=t,this.name=i,this.iterable=r}render(e){return`for(${this.varKind} ${this.name} ${this.loop} ${this.iterable})`+super.render(e)}optimizeNames(e,t){if(super.optimizeNames(e,t))return this.iterable=Xs(this.iterable,e,t),this}get names(){return Yr(super.names,this.iterable.names)}},ha=class extends zi{constructor(e,t,i){super(),this.name=e,this.args=t,this.async=i}render(e){return`${this.async?"async ":""}function ${this.name}(${this.args})`+super.render(e)}};ha.kind="func";var da=class extends ua{render(e){return"return "+super.render(e)}};da.kind="return";var Rd=class extends zi{render(e){let t="try"+super.render(e);return this.catch&&(t+=this.catch.render(e)),this.finally&&(t+=this.finally.render(e)),t}optimizeNodes(){var e,t;return super.optimizeNodes(),(e=this.catch)===null||e===void 0||e.optimizeNodes(),(t=this.finally)===null||t===void 0||t.optimizeNodes(),this}optimizeNames(e,t){var i,r;return super.optimizeNames(e,t),(i=this.catch)===null||i===void 0||i.optimizeNames(e,t),(r=this.finally)===null||r===void 0||r.optimizeNames(e,t),this}get names(){let e=super.names;return this.catch&&Yr(e,this.catch.names),this.finally&&Yr(e,this.finally.names),e}},fa=class extends zi{constructor(e){super(),this.error=e}render(e){return`catch(${this.error})`+super.render(e)}};fa.kind="catch";var pa=class extends zi{render(e){return"finally"+super.render(e)}};pa.kind="finally";var Cd=class{constructor(e,t={}){this._values={},this._blockStarts=[],this._constants={},this.opts={...t,_n:t.lines?`
`:""},this._extScope=e,this._scope=new ni.Scope({parent:e}),this._nodes=[new wd]}toString(){return this._root.render(this.opts)}name(e){return this._scope.name(e)}scopeName(e){return this._extScope.name(e)}scopeValue(e,t){let i=this._extScope.value(e,t);return(this._values[i.prefix]||(this._values[i.prefix]=new Set)).add(i),i}getScopeValue(e,t){return this._extScope.getValue(e,t)}scopeRefs(e){return this._extScope.scopeRefs(e,this._values)}scopeCode(){return this._extScope.scopeCode(this._values)}_def(e,t,i,r){let s=this._scope.toName(t);return i!==void 0&&r&&(this._constants[s.str]=i),this._leafNode(new vd(e,s,i)),s}const(e,t,i){return this._def(ni.varKinds.const,e,t,i)}let(e,t,i){return this._def(ni.varKinds.let,e,t,i)}var(e,t,i){return this._def(ni.varKinds.var,e,t,i)}assign(e,t,i){return this._leafNode(new tu(e,t,i))}add(e,t){return this._leafNode(new xd(e,qe.operators.ADD,t))}code(e){return typeof e=="function"?e():e!==tt.nil&&this._leafNode(new Ed(e)),this}object(...e){let t=["{"];for(let[i,r]of e)t.length>1&&t.push(","),t.push(i),(i!==r||this.opts.es5)&&(t.push(":"),(0,tt.addCodeArg)(t,r));return t.push("}"),new tt._Code(t)}if(e,t,i){if(this._blockNode(new Xr(e)),t&&i)this.code(t).else().code(i).endIf();else if(t)this.code(t).endIf();else if(i)throw new Error('CodeGen: "else" body without "then" body');return this}elseIf(e){return this._elseNode(new Xr(e))}else(){return this._elseNode(new qs)}endIf(){return this._endBlockNode(Xr,qs)}_for(e,t){return this._blockNode(e),t&&this.code(t).endFor(),this}for(e,t){return this._for(new Td(e),t)}forRange(e,t,i,r,s=this.opts.es5?ni.varKinds.var:ni.varKinds.let){let o=this._scope.toName(e);return this._for(new Ad(s,o,t,i),()=>r(o))}forOf(e,t,i,r=ni.varKinds.const){let s=this._scope.toName(e);if(this.opts.es5){let o=t instanceof tt.Name?t:this.var("_arr",t);return this.forRange("_i",0,(0,tt._)`${o}.length`,a=>{this.var(s,(0,tt._)`${o}[${a}]`),i(s)})}return this._for(new nu("of",r,s,t),()=>i(s))}forIn(e,t,i,r=this.opts.es5?ni.varKinds.var:ni.varKinds.const){if(this.opts.ownProperties)return this.forOf(e,(0,tt._)`Object.keys(${t})`,i);let s=this._scope.toName(e);return this._for(new nu("in",r,s,t),()=>i(s))}endFor(){return this._endBlockNode(jr)}label(e){return this._leafNode(new bd(e))}break(e){return this._leafNode(new Sd(e))}return(e){let t=new da;if(this._blockNode(t),this.code(e),t.nodes.length!==1)throw new Error('CodeGen: "return" should have one node');return this._endBlockNode(da)}try(e,t,i){if(!t&&!i)throw new Error('CodeGen: "try" without "catch" and "finally"');let r=new Rd;if(this._blockNode(r),this.code(e),t){let s=this.name("e");this._currNode=r.catch=new fa(s),t(s)}return i&&(this._currNode=r.finally=new pa,this.code(i)),this._endBlockNode(fa,pa)}throw(e){return this._leafNode(new Md(e))}block(e,t){return this._blockStarts.push(this._nodes.length),e&&this.code(e).endBlock(t),this}endBlock(e){let t=this._blockStarts.pop();if(t===void 0)throw new Error("CodeGen: not in self-balancing block");let i=this._nodes.length-t;if(i<0||e!==void 0&&i!==e)throw new Error(`CodeGen: wrong number of nodes: ${i} vs ${e} expected`);return this._nodes.length=t,this}func(e,t=tt.nil,i,r){return this._blockNode(new ha(e,t,i)),r&&this.code(r).endFunc(),this}endFunc(){return this._endBlockNode(ha)}optimize(e=1){for(;e-- >0;)this._root.optimizeNodes(),this._root.optimizeNames(this._root.names,this._constants)}_leafNode(e){return this._currNode.nodes.push(e),this}_blockNode(e){this._currNode.nodes.push(e),this._nodes.push(e)}_endBlockNode(e,t){let i=this._currNode;if(i instanceof e||t&&i instanceof t)return this._nodes.pop(),this;throw new Error(`CodeGen: not in block "${t?`${e.kind}/${t.kind}`:e.kind}"`)}_elseNode(e){let t=this._currNode;if(!(t instanceof Xr))throw new Error('CodeGen: "else" without "if"');return this._currNode=t.else=e,this}get _root(){return this._nodes[0]}get _currNode(){let e=this._nodes;return e[e.length-1]}set _currNode(e){let t=this._nodes;t[t.length-1]=e}};qe.CodeGen=Cd;function Yr(n,e){for(let t in e)n[t]=(n[t]||0)+(e[t]||0);return n}function iu(n,e){return e instanceof tt._CodeOrName?Yr(n,e.names):n}function Xs(n,e,t){if(n instanceof tt.Name)return i(n);if(!r(n))return n;return new tt._Code(n._items.reduce((s,o)=>(o instanceof tt.Name&&(o=i(o)),o instanceof tt._Code?s.push(...o._items):s.push(o),s),[]));function i(s){let o=t[s.str];return o===void 0||e[s.str]!==1?s:(delete e[s.str],o)}function r(s){return s instanceof tt._Code&&s._items.some(o=>o instanceof tt.Name&&e[o.str]===1&&t[o.str]!==void 0)}}function qw(n,e){for(let t in e)n[t]=(n[t]||0)-(e[t]||0)}function jg(n){return typeof n=="boolean"||typeof n=="number"||n===null?!n:(0,tt._)`!${Pd(n)}`}qe.not=jg;var Xw=Yg(qe.operators.AND);function jw(...n){return n.reduce(Xw)}qe.and=jw;var Yw=Yg(qe.operators.OR);function Zw(...n){return n.reduce(Yw)}qe.or=Zw;function Yg(n){return(e,t)=>e===tt.nil?t:t===tt.nil?e:(0,tt._)`${Pd(e)} ${n} ${Pd(t)}`}function Pd(n){return n instanceof tt.Name?n:(0,tt._)`(${n})`}});var Ze=ne(Ye=>{"use strict";Object.defineProperty(Ye,"__esModule",{value:!0});Ye.checkStrictMode=Ye.getErrorPath=Ye.Type=Ye.useFunc=Ye.setEvaluated=Ye.evaluatedPropsToName=Ye.mergeEvaluated=Ye.eachItem=Ye.unescapeJsonPointer=Ye.escapeJsonPointer=Ye.escapeFragment=Ye.unescapeFragment=Ye.schemaRefOrVal=Ye.schemaHasRulesButRef=Ye.schemaHasRules=Ye.checkUnknownRules=Ye.alwaysValidSchema=Ye.toHash=void 0;var _t=Ve(),Kw=la();function Jw(n){let e={};for(let t of n)e[t]=!0;return e}Ye.toHash=Jw;function Qw(n,e){return typeof e=="boolean"?e:Object.keys(e).length===0?!0:(Jg(n,e),!Qg(e,n.self.RULES.all))}Ye.alwaysValidSchema=Qw;function Jg(n,e=n.schema){let{opts:t,self:i}=n;if(!t.strictSchema||typeof e=="boolean")return;let r=i.RULES.keywords;for(let s in e)r[s]||n_(n,`unknown keyword: "${s}"`)}Ye.checkUnknownRules=Jg;function Qg(n,e){if(typeof n=="boolean")return!n;for(let t in n)if(e[t])return!0;return!1}Ye.schemaHasRules=Qg;function eT(n,e){if(typeof n=="boolean")return!n;for(let t in n)if(t!=="$ref"&&e.all[t])return!0;return!1}Ye.schemaHasRulesButRef=eT;function tT({topSchemaRef:n,schemaPath:e},t,i,r){if(!r){if(typeof t=="number"||typeof t=="boolean")return t;if(typeof t=="string")return(0,_t._)`${t}`}return(0,_t._)`${n}${e}${(0,_t.getProperty)(i)}`}Ye.schemaRefOrVal=tT;function nT(n){return e_(decodeURIComponent(n))}Ye.unescapeFragment=nT;function iT(n){return encodeURIComponent(Dd(n))}Ye.escapeFragment=iT;function Dd(n){return typeof n=="number"?`${n}`:n.replace(/~/g,"~0").replace(/\//g,"~1")}Ye.escapeJsonPointer=Dd;function e_(n){return n.replace(/~1/g,"/").replace(/~0/g,"~")}Ye.unescapeJsonPointer=e_;function rT(n,e){if(Array.isArray(n))for(let t of n)e(t);else e(n)}Ye.eachItem=rT;function Zg({mergeNames:n,mergeToName:e,mergeValues:t,resultToName:i}){return(r,s,o,a)=>{let c=o===void 0?s:o instanceof _t.Name?(s instanceof _t.Name?n(r,s,o):e(r,s,o),o):s instanceof _t.Name?(e(r,o,s),s):t(s,o);return a===_t.Name&&!(c instanceof _t.Name)?i(r,c):c}}Ye.mergeEvaluated={props:Zg({mergeNames:(n,e,t)=>n.if((0,_t._)`${t} !== true && ${e} !== undefined`,()=>{n.if((0,_t._)`${e} === true`,()=>n.assign(t,!0),()=>n.assign(t,(0,_t._)`${t} || {}`).code((0,_t._)`Object.assign(${t}, ${e})`))}),mergeToName:(n,e,t)=>n.if((0,_t._)`${t} !== true`,()=>{e===!0?n.assign(t,!0):(n.assign(t,(0,_t._)`${t} || {}`),Nd(n,t,e))}),mergeValues:(n,e)=>n===!0?!0:{...n,...e},resultToName:t_}),items:Zg({mergeNames:(n,e,t)=>n.if((0,_t._)`${t} !== true && ${e} !== undefined`,()=>n.assign(t,(0,_t._)`${e} === true ? true : ${t} > ${e} ? ${t} : ${e}`)),mergeToName:(n,e,t)=>n.if((0,_t._)`${t} !== true`,()=>n.assign(t,e===!0?!0:(0,_t._)`${t} > ${e} ? ${t} : ${e}`)),mergeValues:(n,e)=>n===!0?!0:Math.max(n,e),resultToName:(n,e)=>n.var("items",e)})};function t_(n,e){if(e===!0)return n.var("props",!0);let t=n.var("props",(0,_t._)`{}`);return e!==void 0&&Nd(n,t,e),t}Ye.evaluatedPropsToName=t_;function Nd(n,e,t){Object.keys(t).forEach(i=>n.assign((0,_t._)`${e}${(0,_t.getProperty)(i)}`,!0))}Ye.setEvaluated=Nd;var Kg={};function sT(n,e){return n.scopeValue("func",{ref:e,code:Kg[e.code]||(Kg[e.code]=new Kw._Code(e.code))})}Ye.useFunc=sT;var Id;(function(n){n[n.Num=0]="Num",n[n.Str=1]="Str"})(Id||(Ye.Type=Id={}));function oT(n,e,t){if(n instanceof _t.Name){let i=e===Id.Num;return t?i?(0,_t._)`"[" + ${n} + "]"`:(0,_t._)`"['" + ${n} + "']"`:i?(0,_t._)`"/" + ${n}`:(0,_t._)`"/" + ${n}.replace(/~/g, "~0").replace(/\\//g, "~1")`}return t?(0,_t.getProperty)(n).toString():"/"+Dd(n)}Ye.getErrorPath=oT;function n_(n,e,t=n.opts.strictSchema){if(t){if(e=`strict mode: ${e}`,t===!0)throw new Error(e);n.self.logger.warn(e)}}Ye.checkStrictMode=n_});var Hn=ne(Ld=>{"use strict";Object.defineProperty(Ld,"__esModule",{value:!0});var tn=Ve(),aT={data:new tn.Name("data"),valCxt:new tn.Name("valCxt"),instancePath:new tn.Name("instancePath"),parentData:new tn.Name("parentData"),parentDataProperty:new tn.Name("parentDataProperty"),rootData:new tn.Name("rootData"),dynamicAnchors:new tn.Name("dynamicAnchors"),vErrors:new tn.Name("vErrors"),errors:new tn.Name("errors"),this:new tn.Name("this"),self:new tn.Name("self"),scope:new tn.Name("scope"),json:new tn.Name("json"),jsonPos:new tn.Name("jsonPos"),jsonLen:new tn.Name("jsonLen"),jsonPart:new tn.Name("jsonPart")};Ld.default=aT});var ma=ne(nn=>{"use strict";Object.defineProperty(nn,"__esModule",{value:!0});nn.extendErrors=nn.resetErrorsCount=nn.reportExtraError=nn.reportError=nn.keyword$DataError=nn.keywordError=void 0;var it=Ve(),su=Ze(),dn=Hn();nn.keywordError={message:({keyword:n})=>(0,it.str)`must pass "${n}" keyword validation`};nn.keyword$DataError={message:({keyword:n,schemaType:e})=>e?(0,it.str)`"${n}" keyword must be ${e} ($data)`:(0,it.str)`"${n}" keyword is invalid ($data)`};function cT(n,e=nn.keywordError,t,i){let{it:r}=n,{gen:s,compositeRule:o,allErrors:a}=r,c=s_(n,e,t);i??(o||a)?i_(s,c):r_(r,(0,it._)`[${c}]`)}nn.reportError=cT;function lT(n,e=nn.keywordError,t){let{it:i}=n,{gen:r,compositeRule:s,allErrors:o}=i,a=s_(n,e,t);i_(r,a),s||o||r_(i,dn.default.vErrors)}nn.reportExtraError=lT;function uT(n,e){n.assign(dn.default.errors,e),n.if((0,it._)`${dn.default.vErrors} !== null`,()=>n.if(e,()=>n.assign((0,it._)`${dn.default.vErrors}.length`,e),()=>n.assign(dn.default.vErrors,null)))}nn.resetErrorsCount=uT;function hT({gen:n,keyword:e,schemaValue:t,data:i,errsCount:r,it:s}){if(r===void 0)throw new Error("ajv implementation error");let o=n.name("err");n.forRange("i",r,dn.default.errors,a=>{n.const(o,(0,it._)`${dn.default.vErrors}[${a}]`),n.if((0,it._)`${o}.instancePath === undefined`,()=>n.assign((0,it._)`${o}.instancePath`,(0,it.strConcat)(dn.default.instancePath,s.errorPath))),n.assign((0,it._)`${o}.schemaPath`,(0,it.str)`${s.errSchemaPath}/${e}`),s.opts.verbose&&(n.assign((0,it._)`${o}.schema`,t),n.assign((0,it._)`${o}.data`,i))})}nn.extendErrors=hT;function i_(n,e){let t=n.const("err",e);n.if((0,it._)`${dn.default.vErrors} === null`,()=>n.assign(dn.default.vErrors,(0,it._)`[${t}]`),(0,it._)`${dn.default.vErrors}.push(${t})`),n.code((0,it._)`${dn.default.errors}++`)}function r_(n,e){let{gen:t,validateName:i,schemaEnv:r}=n;r.$async?t.throw((0,it._)`new ${n.ValidationError}(${e})`):(t.assign((0,it._)`${i}.errors`,e),t.return(!1))}var Zr={keyword:new it.Name("keyword"),schemaPath:new it.Name("schemaPath"),params:new it.Name("params"),propertyName:new it.Name("propertyName"),message:new it.Name("message"),schema:new it.Name("schema"),parentSchema:new it.Name("parentSchema")};function s_(n,e,t){let{createErrors:i}=n.it;return i===!1?(0,it._)`{}`:dT(n,e,t)}function dT(n,e,t={}){let{gen:i,it:r}=n,s=[fT(r,t),pT(n,t)];return mT(n,e,s),i.object(...s)}function fT({errorPath:n},{instancePath:e}){let t=e?(0,it.str)`${n}${(0,su.getErrorPath)(e,su.Type.Str)}`:n;return[dn.default.instancePath,(0,it.strConcat)(dn.default.instancePath,t)]}function pT({keyword:n,it:{errSchemaPath:e}},{schemaPath:t,parentSchema:i}){let r=i?e:(0,it.str)`${e}/${n}`;return t&&(r=(0,it.str)`${r}${(0,su.getErrorPath)(t,su.Type.Str)}`),[Zr.schemaPath,r]}function mT(n,{params:e,message:t},i){let{keyword:r,data:s,schemaValue:o,it:a}=n,{opts:c,propertyName:l,topSchemaRef:u,schemaPath:d}=a;i.push([Zr.keyword,r],[Zr.params,typeof e=="function"?e(n):e||(0,it._)`{}`]),c.messages&&i.push([Zr.message,typeof t=="function"?t(n):t]),c.verbose&&i.push([Zr.schema,o],[Zr.parentSchema,(0,it._)`${u}${d}`],[dn.default.data,s]),l&&i.push([Zr.propertyName,l])}});var a_=ne(js=>{"use strict";Object.defineProperty(js,"__esModule",{value:!0});js.boolOrEmptySchema=js.topBoolOrEmptySchema=void 0;var gT=ma(),_T=Ve(),yT=Hn(),vT={message:"boolean schema is false"};function xT(n){let{gen:e,schema:t,validateName:i}=n;t===!1?o_(n,!1):typeof t=="object"&&t.$async===!0?e.return(yT.default.data):(e.assign((0,_T._)`${i}.errors`,null),e.return(!0))}js.topBoolOrEmptySchema=xT;function bT(n,e){let{gen:t,schema:i}=n;i===!1?(t.var(e,!1),o_(n)):t.var(e,!0)}js.boolOrEmptySchema=bT;function o_(n,e){let{gen:t,data:i}=n,r={gen:t,keyword:"false schema",data:i,schema:!1,schemaCode:!1,schemaValue:!1,params:{},it:n};(0,gT.reportError)(r,vT,void 0,e)}});var Ud=ne(Ys=>{"use strict";Object.defineProperty(Ys,"__esModule",{value:!0});Ys.getRules=Ys.isJSONType=void 0;var ST=["string","number","integer","boolean","null","object","array"],MT=new Set(ST);function ET(n){return typeof n=="string"&&MT.has(n)}Ys.isJSONType=ET;function wT(){let n={number:{type:"number",rules:[]},string:{type:"string",rules:[]},array:{type:"array",rules:[]},object:{type:"object",rules:[]}};return{types:{...n,integer:!0,boolean:!0,null:!0},rules:[{rules:[]},n.number,n.string,n.array,n.object],post:{rules:[]},all:{},keywords:{}}}Ys.getRules=wT});var Od=ne(hr=>{"use strict";Object.defineProperty(hr,"__esModule",{value:!0});hr.shouldUseRule=hr.shouldUseGroup=hr.schemaHasRulesForType=void 0;function TT({schema:n,self:e},t){let i=e.RULES.types[t];return i&&i!==!0&&c_(n,i)}hr.schemaHasRulesForType=TT;function c_(n,e){return e.rules.some(t=>l_(n,t))}hr.shouldUseGroup=c_;function l_(n,e){var t;return n[e.keyword]!==void 0||((t=e.definition.implements)===null||t===void 0?void 0:t.some(i=>n[i]!==void 0))}hr.shouldUseRule=l_});var ga=ne(rn=>{"use strict";Object.defineProperty(rn,"__esModule",{value:!0});rn.reportTypeError=rn.checkDataTypes=rn.checkDataType=rn.coerceAndCheckDataType=rn.getJSONTypes=rn.getSchemaTypes=rn.DataType=void 0;var AT=Ud(),RT=Od(),CT=ma(),He=Ve(),u_=Ze(),Zs;(function(n){n[n.Correct=0]="Correct",n[n.Wrong=1]="Wrong"})(Zs||(rn.DataType=Zs={}));function PT(n){let e=h_(n.type);if(e.includes("null")){if(n.nullable===!1)throw new Error("type: null contradicts nullable: false")}else{if(!e.length&&n.nullable!==void 0)throw new Error('"nullable" cannot be used without "type"');n.nullable===!0&&e.push("null")}return e}rn.getSchemaTypes=PT;function h_(n){let e=Array.isArray(n)?n:n?[n]:[];if(e.every(AT.isJSONType))return e;throw new Error("type must be JSONType or JSONType[]: "+e.join(","))}rn.getJSONTypes=h_;function IT(n,e){let{gen:t,data:i,opts:r}=n,s=DT(e,r.coerceTypes),o=e.length>0&&!(s.length===0&&e.length===1&&(0,RT.schemaHasRulesForType)(n,e[0]));if(o){let a=kd(e,i,r.strictNumbers,Zs.Wrong);t.if(a,()=>{s.length?NT(n,e,s):Bd(n)})}return o}rn.coerceAndCheckDataType=IT;var d_=new Set(["string","number","integer","boolean","null"]);function DT(n,e){return e?n.filter(t=>d_.has(t)||e==="array"&&t==="array"):[]}function NT(n,e,t){let{gen:i,data:r,opts:s}=n,o=i.let("dataType",(0,He._)`typeof ${r}`),a=i.let("coerced",(0,He._)`undefined`);s.coerceTypes==="array"&&i.if((0,He._)`${o} == 'object' && Array.isArray(${r}) && ${r}.length == 1`,()=>i.assign(r,(0,He._)`${r}[0]`).assign(o,(0,He._)`typeof ${r}`).if(kd(e,r,s.strictNumbers),()=>i.assign(a,r))),i.if((0,He._)`${a} !== undefined`);for(let l of t)(d_.has(l)||l==="array"&&s.coerceTypes==="array")&&c(l);i.else(),Bd(n),i.endIf(),i.if((0,He._)`${a} !== undefined`,()=>{i.assign(r,a),LT(n,a)});function c(l){switch(l){case"string":i.elseIf((0,He._)`${o} == "number" || ${o} == "boolean"`).assign(a,(0,He._)`"" + ${r}`).elseIf((0,He._)`${r} === null`).assign(a,(0,He._)`""`);return;case"number":i.elseIf((0,He._)`${o} == "boolean" || ${r} === null
              || (${o} == "string" && ${r} && ${r} == +${r})`).assign(a,(0,He._)`+${r}`);return;case"integer":i.elseIf((0,He._)`${o} === "boolean" || ${r} === null
              || (${o} === "string" && ${r} && ${r} == +${r} && !(${r} % 1))`).assign(a,(0,He._)`+${r}`);return;case"boolean":i.elseIf((0,He._)`${r} === "false" || ${r} === 0 || ${r} === null`).assign(a,!1).elseIf((0,He._)`${r} === "true" || ${r} === 1`).assign(a,!0);return;case"null":i.elseIf((0,He._)`${r} === "" || ${r} === 0 || ${r} === false`),i.assign(a,null);return;case"array":i.elseIf((0,He._)`${o} === "string" || ${o} === "number"
              || ${o} === "boolean" || ${r} === null`).assign(a,(0,He._)`[${r}]`)}}}function LT({gen:n,parentData:e,parentDataProperty:t},i){n.if((0,He._)`${e} !== undefined`,()=>n.assign((0,He._)`${e}[${t}]`,i))}function Fd(n,e,t,i=Zs.Correct){let r=i===Zs.Correct?He.operators.EQ:He.operators.NEQ,s;switch(n){case"null":return(0,He._)`${e} ${r} null`;case"array":s=(0,He._)`Array.isArray(${e})`;break;case"object":s=(0,He._)`${e} && typeof ${e} == "object" && !Array.isArray(${e})`;break;case"integer":s=o((0,He._)`!(${e} % 1) && !isNaN(${e})`);break;case"number":s=o();break;default:return(0,He._)`typeof ${e} ${r} ${n}`}return i===Zs.Correct?s:(0,He.not)(s);function o(a=He.nil){return(0,He.and)((0,He._)`typeof ${e} == "number"`,a,t?(0,He._)`isFinite(${e})`:He.nil)}}rn.checkDataType=Fd;function kd(n,e,t,i){if(n.length===1)return Fd(n[0],e,t,i);let r,s=(0,u_.toHash)(n);if(s.array&&s.object){let o=(0,He._)`typeof ${e} != "object"`;r=s.null?o:(0,He._)`!${e} || ${o}`,delete s.null,delete s.array,delete s.object}else r=He.nil;s.number&&delete s.integer;for(let o in s)r=(0,He.and)(r,Fd(o,e,t,i));return r}rn.checkDataTypes=kd;var UT={message:({schema:n})=>`must be ${n}`,params:({schema:n,schemaValue:e})=>typeof n=="string"?(0,He._)`{type: ${n}}`:(0,He._)`{type: ${e}}`};function Bd(n){let e=OT(n);(0,CT.reportError)(e,UT)}rn.reportTypeError=Bd;function OT(n){let{gen:e,data:t,schema:i}=n,r=(0,u_.schemaRefOrVal)(n,i,"type");return{gen:e,keyword:"type",data:t,schema:i.type,schemaCode:r,schemaValue:r,parentSchema:i,params:{},it:n}}});var p_=ne(ou=>{"use strict";Object.defineProperty(ou,"__esModule",{value:!0});ou.assignDefaults=void 0;var Ks=Ve(),FT=Ze();function kT(n,e){let{properties:t,items:i}=n.schema;if(e==="object"&&t)for(let r in t)f_(n,r,t[r].default);else e==="array"&&Array.isArray(i)&&i.forEach((r,s)=>f_(n,s,r.default))}ou.assignDefaults=kT;function f_(n,e,t){let{gen:i,compositeRule:r,data:s,opts:o}=n;if(t===void 0)return;let a=(0,Ks._)`${s}${(0,Ks.getProperty)(e)}`;if(r){(0,FT.checkStrictMode)(n,`default is ignored for: ${a}`);return}let c=(0,Ks._)`${a} === undefined`;o.useDefaults==="empty"&&(c=(0,Ks._)`${c} || ${a} === null || ${a} === ""`),i.if(c,(0,Ks._)`${a} = ${(0,Ks.stringify)(t)}`)}});var Gn=ne(pt=>{"use strict";Object.defineProperty(pt,"__esModule",{value:!0});pt.validateUnion=pt.validateArray=pt.usePattern=pt.callValidateCode=pt.schemaProperties=pt.allSchemaProperties=pt.noPropertyInData=pt.propertyInData=pt.isOwnProperty=pt.hasPropFunc=pt.reportMissingProp=pt.checkMissingProp=pt.checkReportMissingProp=void 0;var St=Ve(),zd=Ze(),dr=Hn(),BT=Ze();function zT(n,e){let{gen:t,data:i,it:r}=n;t.if($d(t,i,e,r.opts.ownProperties),()=>{n.setParams({missingProperty:(0,St._)`${e}`},!0),n.error()})}pt.checkReportMissingProp=zT;function VT({gen:n,data:e,it:{opts:t}},i,r){return(0,St.or)(...i.map(s=>(0,St.and)($d(n,e,s,t.ownProperties),(0,St._)`${r} = ${s}`)))}pt.checkMissingProp=VT;function $T(n,e){n.setParams({missingProperty:e},!0),n.error()}pt.reportMissingProp=$T;function m_(n){return n.scopeValue("func",{ref:Object.prototype.hasOwnProperty,code:(0,St._)`Object.prototype.hasOwnProperty`})}pt.hasPropFunc=m_;function Vd(n,e,t){return(0,St._)`${m_(n)}.call(${e}, ${t})`}pt.isOwnProperty=Vd;function HT(n,e,t,i){let r=(0,St._)`${e}${(0,St.getProperty)(t)} !== undefined`;return i?(0,St._)`${r} && ${Vd(n,e,t)}`:r}pt.propertyInData=HT;function $d(n,e,t,i){let r=(0,St._)`${e}${(0,St.getProperty)(t)} === undefined`;return i?(0,St.or)(r,(0,St.not)(Vd(n,e,t))):r}pt.noPropertyInData=$d;function g_(n){return n?Object.keys(n).filter(e=>e!=="__proto__"):[]}pt.allSchemaProperties=g_;function GT(n,e){return g_(e).filter(t=>!(0,zd.alwaysValidSchema)(n,e[t]))}pt.schemaProperties=GT;function WT({schemaCode:n,data:e,it:{gen:t,topSchemaRef:i,schemaPath:r,errorPath:s},it:o},a,c,l){let u=l?(0,St._)`${n}, ${e}, ${i}${r}`:e,d=[[dr.default.instancePath,(0,St.strConcat)(dr.default.instancePath,s)],[dr.default.parentData,o.parentData],[dr.default.parentDataProperty,o.parentDataProperty],[dr.default.rootData,dr.default.rootData]];o.opts.dynamicRef&&d.push([dr.default.dynamicAnchors,dr.default.dynamicAnchors]);let f=(0,St._)`${u}, ${t.object(...d)}`;return c!==St.nil?(0,St._)`${a}.call(${c}, ${f})`:(0,St._)`${a}(${f})`}pt.callValidateCode=WT;var qT=(0,St._)`new RegExp`;function XT({gen:n,it:{opts:e}},t){let i=e.unicodeRegExp?"u":"",{regExp:r}=e.code,s=r(t,i);return n.scopeValue("pattern",{key:s.toString(),ref:s,code:(0,St._)`${r.code==="new RegExp"?qT:(0,BT.useFunc)(n,r)}(${t}, ${i})`})}pt.usePattern=XT;function jT(n){let{gen:e,data:t,keyword:i,it:r}=n,s=e.name("valid");if(r.allErrors){let a=e.let("valid",!0);return o(()=>e.assign(a,!1)),a}return e.var(s,!0),o(()=>e.break()),s;function o(a){let c=e.const("len",(0,St._)`${t}.length`);e.forRange("i",0,c,l=>{n.subschema({keyword:i,dataProp:l,dataPropType:zd.Type.Num},s),e.if((0,St.not)(s),a)})}}pt.validateArray=jT;function YT(n){let{gen:e,schema:t,keyword:i,it:r}=n;if(!Array.isArray(t))throw new Error("ajv implementation error");if(t.some(c=>(0,zd.alwaysValidSchema)(r,c))&&!r.opts.unevaluated)return;let o=e.let("valid",!1),a=e.name("_valid");e.block(()=>t.forEach((c,l)=>{let u=n.subschema({keyword:i,schemaProp:l,compositeRule:!0},a);e.assign(o,(0,St._)`${o} || ${a}`),n.mergeValidEvaluated(u,a)||e.if((0,St.not)(o))})),n.result(o,()=>n.reset(),()=>n.error(!0))}pt.validateUnion=YT});var v_=ne(yi=>{"use strict";Object.defineProperty(yi,"__esModule",{value:!0});yi.validateKeywordUsage=yi.validSchemaType=yi.funcKeywordCode=yi.macroKeywordCode=void 0;var fn=Ve(),Kr=Hn(),ZT=Gn(),KT=ma();function JT(n,e){let{gen:t,keyword:i,schema:r,parentSchema:s,it:o}=n,a=e.macro.call(o.self,r,s,o),c=y_(t,i,a);o.opts.validateSchema!==!1&&o.self.validateSchema(a,!0);let l=t.name("valid");n.subschema({schema:a,schemaPath:fn.nil,errSchemaPath:`${o.errSchemaPath}/${i}`,topSchemaRef:c,compositeRule:!0},l),n.pass(l,()=>n.error(!0))}yi.macroKeywordCode=JT;function QT(n,e){var t;let{gen:i,keyword:r,schema:s,parentSchema:o,$data:a,it:c}=n;tA(c,e);let l=!a&&e.compile?e.compile.call(c.self,s,o,c):e.validate,u=y_(i,r,l),d=i.let("valid");n.block$data(d,f),n.ok((t=e.valid)!==null&&t!==void 0?t:d);function f(){if(e.errors===!1)g(),e.modifying&&__(n),m(()=>n.error());else{let h=e.async?p():_();e.modifying&&__(n),m(()=>eA(n,h))}}function p(){let h=i.let("ruleErrs",null);return i.try(()=>g((0,fn._)`await `),y=>i.assign(d,!1).if((0,fn._)`${y} instanceof ${c.ValidationError}`,()=>i.assign(h,(0,fn._)`${y}.errors`),()=>i.throw(y))),h}function _(){let h=(0,fn._)`${u}.errors`;return i.assign(h,null),g(fn.nil),h}function g(h=e.async?(0,fn._)`await `:fn.nil){let y=c.opts.passContext?Kr.default.this:Kr.default.self,x=!("compile"in e&&!a||e.schema===!1);i.assign(d,(0,fn._)`${h}${(0,ZT.callValidateCode)(n,u,y,x)}`,e.modifying)}function m(h){var y;i.if((0,fn.not)((y=e.valid)!==null&&y!==void 0?y:d),h)}}yi.funcKeywordCode=QT;function __(n){let{gen:e,data:t,it:i}=n;e.if(i.parentData,()=>e.assign(t,(0,fn._)`${i.parentData}[${i.parentDataProperty}]`))}function eA(n,e){let{gen:t}=n;t.if((0,fn._)`Array.isArray(${e})`,()=>{t.assign(Kr.default.vErrors,(0,fn._)`${Kr.default.vErrors} === null ? ${e} : ${Kr.default.vErrors}.concat(${e})`).assign(Kr.default.errors,(0,fn._)`${Kr.default.vErrors}.length`),(0,KT.extendErrors)(n)},()=>n.error())}function tA({schemaEnv:n},e){if(e.async&&!n.$async)throw new Error("async keyword in sync schema")}function y_(n,e,t){if(t===void 0)throw new Error(`keyword "${e}" failed to compile`);return n.scopeValue("keyword",typeof t=="function"?{ref:t}:{ref:t,code:(0,fn.stringify)(t)})}function nA(n,e,t=!1){return!e.length||e.some(i=>i==="array"?Array.isArray(n):i==="object"?n&&typeof n=="object"&&!Array.isArray(n):typeof n==i||t&&typeof n>"u")}yi.validSchemaType=nA;function iA({schema:n,opts:e,self:t,errSchemaPath:i},r,s){if(Array.isArray(r.keyword)?!r.keyword.includes(s):r.keyword!==s)throw new Error("ajv implementation error");let o=r.dependencies;if(o?.some(a=>!Object.prototype.hasOwnProperty.call(n,a)))throw new Error(`parent schema must have dependencies of ${s}: ${o.join(",")}`);if(r.validateSchema&&!r.validateSchema(n[s])){let c=`keyword "${s}" value is invalid at path "${i}": `+t.errorsText(r.validateSchema.errors);if(e.validateSchema==="log")t.logger.error(c);else throw new Error(c)}}yi.validateKeywordUsage=iA});var b_=ne(fr=>{"use strict";Object.defineProperty(fr,"__esModule",{value:!0});fr.extendSubschemaMode=fr.extendSubschemaData=fr.getSubschema=void 0;var vi=Ve(),x_=Ze();function rA(n,{keyword:e,schemaProp:t,schema:i,schemaPath:r,errSchemaPath:s,topSchemaRef:o}){if(e!==void 0&&i!==void 0)throw new Error('both "keyword" and "schema" passed, only one allowed');if(e!==void 0){let a=n.schema[e];return t===void 0?{schema:a,schemaPath:(0,vi._)`${n.schemaPath}${(0,vi.getProperty)(e)}`,errSchemaPath:`${n.errSchemaPath}/${e}`}:{schema:a[t],schemaPath:(0,vi._)`${n.schemaPath}${(0,vi.getProperty)(e)}${(0,vi.getProperty)(t)}`,errSchemaPath:`${n.errSchemaPath}/${e}/${(0,x_.escapeFragment)(t)}`}}if(i!==void 0){if(r===void 0||s===void 0||o===void 0)throw new Error('"schemaPath", "errSchemaPath" and "topSchemaRef" are required with "schema"');return{schema:i,schemaPath:r,topSchemaRef:o,errSchemaPath:s}}throw new Error('either "keyword" or "schema" must be passed')}fr.getSubschema=rA;function sA(n,e,{dataProp:t,dataPropType:i,data:r,dataTypes:s,propertyName:o}){if(r!==void 0&&t!==void 0)throw new Error('both "data" and "dataProp" passed, only one allowed');let{gen:a}=e;if(t!==void 0){let{errorPath:l,dataPathArr:u,opts:d}=e,f=a.let("data",(0,vi._)`${e.data}${(0,vi.getProperty)(t)}`,!0);c(f),n.errorPath=(0,vi.str)`${l}${(0,x_.getErrorPath)(t,i,d.jsPropertySyntax)}`,n.parentDataProperty=(0,vi._)`${t}`,n.dataPathArr=[...u,n.parentDataProperty]}if(r!==void 0){let l=r instanceof vi.Name?r:a.let("data",r,!0);c(l),o!==void 0&&(n.propertyName=o)}s&&(n.dataTypes=s);function c(l){n.data=l,n.dataLevel=e.dataLevel+1,n.dataTypes=[],e.definedProperties=new Set,n.parentData=e.data,n.dataNames=[...e.dataNames,l]}}fr.extendSubschemaData=sA;function oA(n,{jtdDiscriminator:e,jtdMetadata:t,compositeRule:i,createErrors:r,allErrors:s}){i!==void 0&&(n.compositeRule=i),r!==void 0&&(n.createErrors=r),s!==void 0&&(n.allErrors=s),n.jtdDiscriminator=e,n.jtdMetadata=t}fr.extendSubschemaMode=oA});var Hd=ne((BL,S_)=>{"use strict";S_.exports=function n(e,t){if(e===t)return!0;if(e&&t&&typeof e=="object"&&typeof t=="object"){if(e.constructor!==t.constructor)return!1;var i,r,s;if(Array.isArray(e)){if(i=e.length,i!=t.length)return!1;for(r=i;r--!==0;)if(!n(e[r],t[r]))return!1;return!0}if(e.constructor===RegExp)return e.source===t.source&&e.flags===t.flags;if(e.valueOf!==Object.prototype.valueOf)return e.valueOf()===t.valueOf();if(e.toString!==Object.prototype.toString)return e.toString()===t.toString();if(s=Object.keys(e),i=s.length,i!==Object.keys(t).length)return!1;for(r=i;r--!==0;)if(!Object.prototype.hasOwnProperty.call(t,s[r]))return!1;for(r=i;r--!==0;){var o=s[r];if(!n(e[o],t[o]))return!1}return!0}return e!==e&&t!==t}});var E_=ne((zL,M_)=>{"use strict";var pr=M_.exports=function(n,e,t){typeof e=="function"&&(t=e,e={}),t=e.cb||t;var i=typeof t=="function"?t:t.pre||function(){},r=t.post||function(){};au(e,i,r,n,"",n)};pr.keywords={additionalItems:!0,items:!0,contains:!0,additionalProperties:!0,propertyNames:!0,not:!0,if:!0,then:!0,else:!0};pr.arrayKeywords={items:!0,allOf:!0,anyOf:!0,oneOf:!0};pr.propsKeywords={$defs:!0,definitions:!0,properties:!0,patternProperties:!0,dependencies:!0};pr.skipKeywords={default:!0,enum:!0,const:!0,required:!0,maximum:!0,minimum:!0,exclusiveMaximum:!0,exclusiveMinimum:!0,multipleOf:!0,maxLength:!0,minLength:!0,pattern:!0,format:!0,maxItems:!0,minItems:!0,uniqueItems:!0,maxProperties:!0,minProperties:!0};function au(n,e,t,i,r,s,o,a,c,l){if(i&&typeof i=="object"&&!Array.isArray(i)){e(i,r,s,o,a,c,l);for(var u in i){var d=i[u];if(Array.isArray(d)){if(u in pr.arrayKeywords)for(var f=0;f<d.length;f++)au(n,e,t,d[f],r+"/"+u+"/"+f,s,r,u,i,f)}else if(u in pr.propsKeywords){if(d&&typeof d=="object")for(var p in d)au(n,e,t,d[p],r+"/"+u+"/"+aA(p),s,r,u,i,p)}else(u in pr.keywords||n.allKeys&&!(u in pr.skipKeywords))&&au(n,e,t,d,r+"/"+u,s,r,u,i)}t(i,r,s,o,a,c,l)}}function aA(n){return n.replace(/~/g,"~0").replace(/\//g,"~1")}});var _a=ne(Sn=>{"use strict";Object.defineProperty(Sn,"__esModule",{value:!0});Sn.getSchemaRefs=Sn.resolveUrl=Sn.normalizeId=Sn._getFullPath=Sn.getFullPath=Sn.inlineRef=void 0;var cA=Ze(),lA=Hd(),uA=E_(),hA=new Set(["type","format","pattern","maxLength","minLength","maxProperties","minProperties","maxItems","minItems","maximum","minimum","uniqueItems","multipleOf","required","enum","const"]);function dA(n,e=!0){return typeof n=="boolean"?!0:e===!0?!Gd(n):e?w_(n)<=e:!1}Sn.inlineRef=dA;var fA=new Set(["$ref","$recursiveRef","$recursiveAnchor","$dynamicRef","$dynamicAnchor"]);function Gd(n){for(let e in n){if(fA.has(e))return!0;let t=n[e];if(Array.isArray(t)&&t.some(Gd)||typeof t=="object"&&Gd(t))return!0}return!1}function w_(n){let e=0;for(let t in n){if(t==="$ref")return 1/0;if(e++,!hA.has(t)&&(typeof n[t]=="object"&&(0,cA.eachItem)(n[t],i=>e+=w_(i)),e===1/0))return 1/0}return e}function T_(n,e="",t){t!==!1&&(e=Js(e));let i=n.parse(e);return A_(n,i)}Sn.getFullPath=T_;function A_(n,e){return n.serialize(e).split("#")[0]+"#"}Sn._getFullPath=A_;var pA=/#\/?$/;function Js(n){return n?n.replace(pA,""):""}Sn.normalizeId=Js;function mA(n,e,t){return t=Js(t),n.resolve(e,t)}Sn.resolveUrl=mA;var gA=/^[a-z_][-a-z0-9._]*$/i;function _A(n,e){if(typeof n=="boolean")return{};let{schemaId:t,uriResolver:i}=this.opts,r=Js(n[t]||e),s={"":r},o=T_(i,r,!1),a={},c=new Set;return uA(n,{allKeys:!0},(d,f,p,_)=>{if(_===void 0)return;let g=o+f,m=s[_];typeof d[t]=="string"&&(m=h.call(this,d[t])),y.call(this,d.$anchor),y.call(this,d.$dynamicAnchor),s[f]=m;function h(x){let v=this.opts.uriResolver.resolve;if(x=Js(m?v(m,x):x),c.has(x))throw u(x);c.add(x);let w=this.refs[x];return typeof w=="string"&&(w=this.refs[w]),typeof w=="object"?l(d,w.schema,x):x!==Js(g)&&(x[0]==="#"?(l(d,a[x],x),a[x]=d):this.refs[x]=g),x}function y(x){if(typeof x=="string"){if(!gA.test(x))throw new Error(`invalid anchor "${x}"`);h.call(this,`#${x}`)}}}),a;function l(d,f,p){if(f!==void 0&&!lA(d,f))throw u(p)}function u(d){return new Error(`reference "${d}" resolves to more than one schema`)}}Sn.getSchemaRefs=_A});var xa=ne(mr=>{"use strict";Object.defineProperty(mr,"__esModule",{value:!0});mr.getData=mr.KeywordCxt=mr.validateFunctionCode=void 0;var D_=a_(),R_=ga(),qd=Od(),cu=ga(),yA=p_(),va=v_(),Wd=b_(),xe=Ve(),Ue=Hn(),vA=_a(),Vi=Ze(),ya=ma();function xA(n){if(U_(n)&&(O_(n),L_(n))){MA(n);return}N_(n,()=>(0,D_.topBoolOrEmptySchema)(n))}mr.validateFunctionCode=xA;function N_({gen:n,validateName:e,schema:t,schemaEnv:i,opts:r},s){r.code.es5?n.func(e,(0,xe._)`${Ue.default.data}, ${Ue.default.valCxt}`,i.$async,()=>{n.code((0,xe._)`"use strict"; ${C_(t,r)}`),SA(n,r),n.code(s)}):n.func(e,(0,xe._)`${Ue.default.data}, ${bA(r)}`,i.$async,()=>n.code(C_(t,r)).code(s))}function bA(n){return(0,xe._)`{${Ue.default.instancePath}="", ${Ue.default.parentData}, ${Ue.default.parentDataProperty}, ${Ue.default.rootData}=${Ue.default.data}${n.dynamicRef?(0,xe._)`, ${Ue.default.dynamicAnchors}={}`:xe.nil}}={}`}function SA(n,e){n.if(Ue.default.valCxt,()=>{n.var(Ue.default.instancePath,(0,xe._)`${Ue.default.valCxt}.${Ue.default.instancePath}`),n.var(Ue.default.parentData,(0,xe._)`${Ue.default.valCxt}.${Ue.default.parentData}`),n.var(Ue.default.parentDataProperty,(0,xe._)`${Ue.default.valCxt}.${Ue.default.parentDataProperty}`),n.var(Ue.default.rootData,(0,xe._)`${Ue.default.valCxt}.${Ue.default.rootData}`),e.dynamicRef&&n.var(Ue.default.dynamicAnchors,(0,xe._)`${Ue.default.valCxt}.${Ue.default.dynamicAnchors}`)},()=>{n.var(Ue.default.instancePath,(0,xe._)`""`),n.var(Ue.default.parentData,(0,xe._)`undefined`),n.var(Ue.default.parentDataProperty,(0,xe._)`undefined`),n.var(Ue.default.rootData,Ue.default.data),e.dynamicRef&&n.var(Ue.default.dynamicAnchors,(0,xe._)`{}`)})}function MA(n){let{schema:e,opts:t,gen:i}=n;N_(n,()=>{t.$comment&&e.$comment&&k_(n),RA(n),i.let(Ue.default.vErrors,null),i.let(Ue.default.errors,0),t.unevaluated&&EA(n),F_(n),IA(n)})}function EA(n){let{gen:e,validateName:t}=n;n.evaluated=e.const("evaluated",(0,xe._)`${t}.evaluated`),e.if((0,xe._)`${n.evaluated}.dynamicProps`,()=>e.assign((0,xe._)`${n.evaluated}.props`,(0,xe._)`undefined`)),e.if((0,xe._)`${n.evaluated}.dynamicItems`,()=>e.assign((0,xe._)`${n.evaluated}.items`,(0,xe._)`undefined`))}function C_(n,e){let t=typeof n=="object"&&n[e.schemaId];return t&&(e.code.source||e.code.process)?(0,xe._)`/*# sourceURL=${t} */`:xe.nil}function wA(n,e){if(U_(n)&&(O_(n),L_(n))){TA(n,e);return}(0,D_.boolOrEmptySchema)(n,e)}function L_({schema:n,self:e}){if(typeof n=="boolean")return!n;for(let t in n)if(e.RULES.all[t])return!0;return!1}function U_(n){return typeof n.schema!="boolean"}function TA(n,e){let{schema:t,gen:i,opts:r}=n;r.$comment&&t.$comment&&k_(n),CA(n),PA(n);let s=i.const("_errs",Ue.default.errors);F_(n,s),i.var(e,(0,xe._)`${s} === ${Ue.default.errors}`)}function O_(n){(0,Vi.checkUnknownRules)(n),AA(n)}function F_(n,e){if(n.opts.jtd)return P_(n,[],!1,e);let t=(0,R_.getSchemaTypes)(n.schema),i=(0,R_.coerceAndCheckDataType)(n,t);P_(n,t,!i,e)}function AA(n){let{schema:e,errSchemaPath:t,opts:i,self:r}=n;e.$ref&&i.ignoreKeywordsWithRef&&(0,Vi.schemaHasRulesButRef)(e,r.RULES)&&r.logger.warn(`$ref: keywords ignored in schema at path "${t}"`)}function RA(n){let{schema:e,opts:t}=n;e.default!==void 0&&t.useDefaults&&t.strictSchema&&(0,Vi.checkStrictMode)(n,"default is ignored in the schema root")}function CA(n){let e=n.schema[n.opts.schemaId];e&&(n.baseId=(0,vA.resolveUrl)(n.opts.uriResolver,n.baseId,e))}function PA(n){if(n.schema.$async&&!n.schemaEnv.$async)throw new Error("async schema in sync schema")}function k_({gen:n,schemaEnv:e,schema:t,errSchemaPath:i,opts:r}){let s=t.$comment;if(r.$comment===!0)n.code((0,xe._)`${Ue.default.self}.logger.log(${s})`);else if(typeof r.$comment=="function"){let o=(0,xe.str)`${i}/$comment`,a=n.scopeValue("root",{ref:e.root});n.code((0,xe._)`${Ue.default.self}.opts.$comment(${s}, ${o}, ${a}.schema)`)}}function IA(n){let{gen:e,schemaEnv:t,validateName:i,ValidationError:r,opts:s}=n;t.$async?e.if((0,xe._)`${Ue.default.errors} === 0`,()=>e.return(Ue.default.data),()=>e.throw((0,xe._)`new ${r}(${Ue.default.vErrors})`)):(e.assign((0,xe._)`${i}.errors`,Ue.default.vErrors),s.unevaluated&&DA(n),e.return((0,xe._)`${Ue.default.errors} === 0`))}function DA({gen:n,evaluated:e,props:t,items:i}){t instanceof xe.Name&&n.assign((0,xe._)`${e}.props`,t),i instanceof xe.Name&&n.assign((0,xe._)`${e}.items`,i)}function P_(n,e,t,i){let{gen:r,schema:s,data:o,allErrors:a,opts:c,self:l}=n,{RULES:u}=l;if(s.$ref&&(c.ignoreKeywordsWithRef||!(0,Vi.schemaHasRulesButRef)(s,u))){r.block(()=>z_(n,"$ref",u.all.$ref.definition));return}c.jtd||NA(n,e),r.block(()=>{for(let f of u.rules)d(f);d(u.post)});function d(f){(0,qd.shouldUseGroup)(s,f)&&(f.type?(r.if((0,cu.checkDataType)(f.type,o,c.strictNumbers)),I_(n,f),e.length===1&&e[0]===f.type&&t&&(r.else(),(0,cu.reportTypeError)(n)),r.endIf()):I_(n,f),a||r.if((0,xe._)`${Ue.default.errors} === ${i||0}`))}}function I_(n,e){let{gen:t,schema:i,opts:{useDefaults:r}}=n;r&&(0,yA.assignDefaults)(n,e.type),t.block(()=>{for(let s of e.rules)(0,qd.shouldUseRule)(i,s)&&z_(n,s.keyword,s.definition,e.type)})}function NA(n,e){n.schemaEnv.meta||!n.opts.strictTypes||(LA(n,e),n.opts.allowUnionTypes||UA(n,e),OA(n,n.dataTypes))}function LA(n,e){if(e.length){if(!n.dataTypes.length){n.dataTypes=e;return}e.forEach(t=>{B_(n.dataTypes,t)||Xd(n,`type "${t}" not allowed by context "${n.dataTypes.join(",")}"`)}),kA(n,e)}}function UA(n,e){e.length>1&&!(e.length===2&&e.includes("null"))&&Xd(n,"use allowUnionTypes to allow union type keyword")}function OA(n,e){let t=n.self.RULES.all;for(let i in t){let r=t[i];if(typeof r=="object"&&(0,qd.shouldUseRule)(n.schema,r)){let{type:s}=r.definition;s.length&&!s.some(o=>FA(e,o))&&Xd(n,`missing type "${s.join(",")}" for keyword "${i}"`)}}}function FA(n,e){return n.includes(e)||e==="number"&&n.includes("integer")}function B_(n,e){return n.includes(e)||e==="integer"&&n.includes("number")}function kA(n,e){let t=[];for(let i of n.dataTypes)B_(e,i)?t.push(i):e.includes("integer")&&i==="number"&&t.push("integer");n.dataTypes=t}function Xd(n,e){let t=n.schemaEnv.baseId+n.errSchemaPath;e+=` at "${t}" (strictTypes)`,(0,Vi.checkStrictMode)(n,e,n.opts.strictTypes)}var lu=class{constructor(e,t,i){if((0,va.validateKeywordUsage)(e,t,i),this.gen=e.gen,this.allErrors=e.allErrors,this.keyword=i,this.data=e.data,this.schema=e.schema[i],this.$data=t.$data&&e.opts.$data&&this.schema&&this.schema.$data,this.schemaValue=(0,Vi.schemaRefOrVal)(e,this.schema,i,this.$data),this.schemaType=t.schemaType,this.parentSchema=e.schema,this.params={},this.it=e,this.def=t,this.$data)this.schemaCode=e.gen.const("vSchema",V_(this.$data,e));else if(this.schemaCode=this.schemaValue,!(0,va.validSchemaType)(this.schema,t.schemaType,t.allowUndefined))throw new Error(`${i} value must be ${JSON.stringify(t.schemaType)}`);("code"in t?t.trackErrors:t.errors!==!1)&&(this.errsCount=e.gen.const("_errs",Ue.default.errors))}result(e,t,i){this.failResult((0,xe.not)(e),t,i)}failResult(e,t,i){this.gen.if(e),i?i():this.error(),t?(this.gen.else(),t(),this.allErrors&&this.gen.endIf()):this.allErrors?this.gen.endIf():this.gen.else()}pass(e,t){this.failResult((0,xe.not)(e),void 0,t)}fail(e){if(e===void 0){this.error(),this.allErrors||this.gen.if(!1);return}this.gen.if(e),this.error(),this.allErrors?this.gen.endIf():this.gen.else()}fail$data(e){if(!this.$data)return this.fail(e);let{schemaCode:t}=this;this.fail((0,xe._)`${t} !== undefined && (${(0,xe.or)(this.invalid$data(),e)})`)}error(e,t,i){if(t){this.setParams(t),this._error(e,i),this.setParams({});return}this._error(e,i)}_error(e,t){(e?ya.reportExtraError:ya.reportError)(this,this.def.error,t)}$dataError(){(0,ya.reportError)(this,this.def.$dataError||ya.keyword$DataError)}reset(){if(this.errsCount===void 0)throw new Error('add "trackErrors" to keyword definition');(0,ya.resetErrorsCount)(this.gen,this.errsCount)}ok(e){this.allErrors||this.gen.if(e)}setParams(e,t){t?Object.assign(this.params,e):this.params=e}block$data(e,t,i=xe.nil){this.gen.block(()=>{this.check$data(e,i),t()})}check$data(e=xe.nil,t=xe.nil){if(!this.$data)return;let{gen:i,schemaCode:r,schemaType:s,def:o}=this;i.if((0,xe.or)((0,xe._)`${r} === undefined`,t)),e!==xe.nil&&i.assign(e,!0),(s.length||o.validateSchema)&&(i.elseIf(this.invalid$data()),this.$dataError(),e!==xe.nil&&i.assign(e,!1)),i.else()}invalid$data(){let{gen:e,schemaCode:t,schemaType:i,def:r,it:s}=this;return(0,xe.or)(o(),a());function o(){if(i.length){if(!(t instanceof xe.Name))throw new Error("ajv implementation error");let c=Array.isArray(i)?i:[i];return(0,xe._)`${(0,cu.checkDataTypes)(c,t,s.opts.strictNumbers,cu.DataType.Wrong)}`}return xe.nil}function a(){if(r.validateSchema){let c=e.scopeValue("validate$data",{ref:r.validateSchema});return(0,xe._)`!${c}(${t})`}return xe.nil}}subschema(e,t){let i=(0,Wd.getSubschema)(this.it,e);(0,Wd.extendSubschemaData)(i,this.it,e),(0,Wd.extendSubschemaMode)(i,e);let r={...this.it,...i,items:void 0,props:void 0};return wA(r,t),r}mergeEvaluated(e,t){let{it:i,gen:r}=this;i.opts.unevaluated&&(i.props!==!0&&e.props!==void 0&&(i.props=Vi.mergeEvaluated.props(r,e.props,i.props,t)),i.items!==!0&&e.items!==void 0&&(i.items=Vi.mergeEvaluated.items(r,e.items,i.items,t)))}mergeValidEvaluated(e,t){let{it:i,gen:r}=this;if(i.opts.unevaluated&&(i.props!==!0||i.items!==!0))return r.if(t,()=>this.mergeEvaluated(e,xe.Name)),!0}};mr.KeywordCxt=lu;function z_(n,e,t,i){let r=new lu(n,t,e);"code"in t?t.code(r,i):r.$data&&t.validate?(0,va.funcKeywordCode)(r,t):"macro"in t?(0,va.macroKeywordCode)(r,t):(t.compile||t.validate)&&(0,va.funcKeywordCode)(r,t)}var BA=/^\/(?:[^~]|~0|~1)*$/,zA=/^([0-9]+)(#|\/(?:[^~]|~0|~1)*)?$/;function V_(n,{dataLevel:e,dataNames:t,dataPathArr:i}){let r,s;if(n==="")return Ue.default.rootData;if(n[0]==="/"){if(!BA.test(n))throw new Error(`Invalid JSON-pointer: ${n}`);r=n,s=Ue.default.rootData}else{let l=zA.exec(n);if(!l)throw new Error(`Invalid JSON-pointer: ${n}`);let u=+l[1];if(r=l[2],r==="#"){if(u>=e)throw new Error(c("property/index",u));return i[e-u]}if(u>e)throw new Error(c("data",u));if(s=t[e-u],!r)return s}let o=s,a=r.split("/");for(let l of a)l&&(s=(0,xe._)`${s}${(0,xe.getProperty)((0,Vi.unescapeJsonPointer)(l))}`,o=(0,xe._)`${o} && ${s}`);return o;function c(l,u){return`Cannot access ${l} ${u} levels up, current level is ${e}`}}mr.getData=V_});var uu=ne(Yd=>{"use strict";Object.defineProperty(Yd,"__esModule",{value:!0});var jd=class extends Error{constructor(e){super("validation failed"),this.errors=e,this.ajv=this.validation=!0}};Yd.default=jd});var ba=ne(Jd=>{"use strict";Object.defineProperty(Jd,"__esModule",{value:!0});var Zd=_a(),Kd=class extends Error{constructor(e,t,i,r){super(r||`can't resolve reference ${i} from id ${t}`),this.missingRef=(0,Zd.resolveUrl)(e,t,i),this.missingSchema=(0,Zd.normalizeId)((0,Zd.getFullPath)(e,this.missingRef))}};Jd.default=Kd});var Sa=ne(Wn=>{"use strict";Object.defineProperty(Wn,"__esModule",{value:!0});Wn.resolveSchema=Wn.getCompilingSchema=Wn.resolveRef=Wn.compileSchema=Wn.SchemaEnv=void 0;var ii=Ve(),VA=uu(),Jr=Hn(),ri=_a(),$_=Ze(),$A=xa(),Qs=class{constructor(e){var t;this.refs={},this.dynamicAnchors={};let i;typeof e.schema=="object"&&(i=e.schema),this.schema=e.schema,this.schemaId=e.schemaId,this.root=e.root||this,this.baseId=(t=e.baseId)!==null&&t!==void 0?t:(0,ri.normalizeId)(i?.[e.schemaId||"$id"]),this.schemaPath=e.schemaPath,this.localRefs=e.localRefs,this.meta=e.meta,this.$async=i?.$async,this.refs={}}};Wn.SchemaEnv=Qs;function ef(n){let e=H_.call(this,n);if(e)return e;let t=(0,ri.getFullPath)(this.opts.uriResolver,n.root.baseId),{es5:i,lines:r}=this.opts.code,{ownProperties:s}=this.opts,o=new ii.CodeGen(this.scope,{es5:i,lines:r,ownProperties:s}),a;n.$async&&(a=o.scopeValue("Error",{ref:VA.default,code:(0,ii._)`require("ajv/dist/runtime/validation_error").default`}));let c=o.scopeName("validate");n.validateName=c;let l={gen:o,allErrors:this.opts.allErrors,data:Jr.default.data,parentData:Jr.default.parentData,parentDataProperty:Jr.default.parentDataProperty,dataNames:[Jr.default.data],dataPathArr:[ii.nil],dataLevel:0,dataTypes:[],definedProperties:new Set,topSchemaRef:o.scopeValue("schema",this.opts.code.source===!0?{ref:n.schema,code:(0,ii.stringify)(n.schema)}:{ref:n.schema}),validateName:c,ValidationError:a,schema:n.schema,schemaEnv:n,rootId:t,baseId:n.baseId||t,schemaPath:ii.nil,errSchemaPath:n.schemaPath||(this.opts.jtd?"":"#"),errorPath:(0,ii._)`""`,opts:this.opts,self:this},u;try{this._compilations.add(n),(0,$A.validateFunctionCode)(l),o.optimize(this.opts.code.optimize);let d=o.toString();u=`${o.scopeRefs(Jr.default.scope)}return ${d}`,this.opts.code.process&&(u=this.opts.code.process(u,n));let p=new Function(`${Jr.default.self}`,`${Jr.default.scope}`,u)(this,this.scope.get());if(this.scope.value(c,{ref:p}),p.errors=null,p.schema=n.schema,p.schemaEnv=n,n.$async&&(p.$async=!0),this.opts.code.source===!0&&(p.source={validateName:c,validateCode:d,scopeValues:o._values}),this.opts.unevaluated){let{props:_,items:g}=l;p.evaluated={props:_ instanceof ii.Name?void 0:_,items:g instanceof ii.Name?void 0:g,dynamicProps:_ instanceof ii.Name,dynamicItems:g instanceof ii.Name},p.source&&(p.source.evaluated=(0,ii.stringify)(p.evaluated))}return n.validate=p,n}catch(d){throw delete n.validate,delete n.validateName,u&&this.logger.error("Error compiling schema, function code:",u),d}finally{this._compilations.delete(n)}}Wn.compileSchema=ef;function HA(n,e,t){var i;t=(0,ri.resolveUrl)(this.opts.uriResolver,e,t);let r=n.refs[t];if(r)return r;let s=qA.call(this,n,t);if(s===void 0){let o=(i=n.localRefs)===null||i===void 0?void 0:i[t],{schemaId:a}=this.opts;o&&(s=new Qs({schema:o,schemaId:a,root:n,baseId:e}))}if(s!==void 0)return n.refs[t]=GA.call(this,s)}Wn.resolveRef=HA;function GA(n){return(0,ri.inlineRef)(n.schema,this.opts.inlineRefs)?n.schema:n.validate?n:ef.call(this,n)}function H_(n){for(let e of this._compilations)if(WA(e,n))return e}Wn.getCompilingSchema=H_;function WA(n,e){return n.schema===e.schema&&n.root===e.root&&n.baseId===e.baseId}function qA(n,e){let t;for(;typeof(t=this.refs[e])=="string";)e=t;return t||this.schemas[e]||hu.call(this,n,e)}function hu(n,e){let t=this.opts.uriResolver.parse(e),i=(0,ri._getFullPath)(this.opts.uriResolver,t),r=(0,ri.getFullPath)(this.opts.uriResolver,n.baseId,void 0);if(Object.keys(n.schema).length>0&&i===r)return Qd.call(this,t,n);let s=(0,ri.normalizeId)(i),o=this.refs[s]||this.schemas[s];if(typeof o=="string"){let a=hu.call(this,n,o);return typeof a?.schema!="object"?void 0:Qd.call(this,t,a)}if(typeof o?.schema=="object"){if(o.validate||ef.call(this,o),s===(0,ri.normalizeId)(e)){let{schema:a}=o,{schemaId:c}=this.opts,l=a[c];return l&&(r=(0,ri.resolveUrl)(this.opts.uriResolver,r,l)),new Qs({schema:a,schemaId:c,root:n,baseId:r})}return Qd.call(this,t,o)}}Wn.resolveSchema=hu;var XA=new Set(["properties","patternProperties","enum","dependencies","definitions"]);function Qd(n,{baseId:e,schema:t,root:i}){var r;if(((r=n.fragment)===null||r===void 0?void 0:r[0])!=="/")return;for(let a of n.fragment.slice(1).split("/")){if(typeof t=="boolean")return;let c=t[(0,$_.unescapeFragment)(a)];if(c===void 0)return;t=c;let l=typeof t=="object"&&t[this.opts.schemaId];!XA.has(a)&&l&&(e=(0,ri.resolveUrl)(this.opts.uriResolver,e,l))}let s;if(typeof t!="boolean"&&t.$ref&&!(0,$_.schemaHasRulesButRef)(t,this.RULES)){let a=(0,ri.resolveUrl)(this.opts.uriResolver,e,t.$ref);s=hu.call(this,i,a)}let{schemaId:o}=this.opts;if(s=s||new Qs({schema:t,schemaId:o,root:i,baseId:e}),s.schema!==s.root.schema)return s}});var G_=ne((qL,jA)=>{jA.exports={$id:"https://raw.githubusercontent.com/ajv-validator/ajv/master/lib/refs/data.json#",description:"Meta-schema for $data reference (JSON AnySchema extension proposal)",type:"object",required:["$data"],properties:{$data:{type:"string",anyOf:[{format:"relative-json-pointer"},{format:"json-pointer"}]}},additionalProperties:!1}});var af=ne((XL,J_)=>{"use strict";var YA=RegExp.prototype.test.bind(/^[\da-f]{8}-[\da-f]{4}-[\da-f]{4}-[\da-f]{4}-[\da-f]{12}$/iu),nf=RegExp.prototype.test.bind(/^(?:(?:25[0-5]|2[0-4]\d|1\d{2}|[1-9]\d|\d)\.){3}(?:25[0-5]|2[0-4]\d|1\d{2}|[1-9]\d|\d)$/u),ZA=RegExp.prototype.test.bind(/^\d*$/u),Qr=RegExp.prototype.test.bind(/^[\da-f]{2}$/iu),rf=RegExp.prototype.test.bind(/^[\da-z\-._~]$/iu),q_=RegExp.prototype.test.bind(/^[A-Za-z0-9\-._~!$&'()*+,;=:@/]$/u),sf=RegExp.prototype.test.bind(/^[A-Za-z0-9\-._~!$&'()*+,;=:@/?]$/u),KA=RegExp.prototype.test.bind(/^[A-Za-z0-9\-._~!$&'()*+,;=:]$/u),Mn=new Array(256);{let n="0123456789ABCDEF";for(let e=0;e<256;e++)Mn[e]="%"+n[e>>4]+n[e&15]}function sn(n){return n<2048?Mn[192|n>>6]+Mn[128|n&63]:n<65536?Mn[224|n>>12]+Mn[128|n>>6&63]+Mn[128|n&63]:Mn[240|n>>18]+Mn[128|n>>12&63]+Mn[128|n>>6&63]+Mn[128|n&63]}function JA(n){let e="",t=0,i=0;for(i=0;i<n.length;i++)if(t=n[i].charCodeAt(0),t!==48){if(!(t>=48&&t<=57||t>=65&&t<=70||t>=97&&t<=102))return"";e+=n[i];break}for(i+=1;i<n.length;i++){if(t=n[i].charCodeAt(0),!(t>=48&&t<=57||t>=65&&t<=70||t>=97&&t<=102))return"";e+=n[i]}return e}var QA=RegExp.prototype.test.bind(/^[\dA-Fa-f]{1,4}$/),e1=RegExp.prototype.test.bind(/^[vV][\dA-Fa-f]+\.[A-Za-z\d\-._~!$&'()*+,;=:]+$/),t1=RegExp.prototype.test.bind(/^[A-Za-z\d\-._~]$/),n1=RegExp.prototype.test.bind(/[^!"$&'()*+,\-.;=_`a-z{}~]/u);function i1(n){if(n.length===0)return!1;for(let e=0;e<n.length;e++)if(!t1(n[e])){if(n[e]==="%"&&e+2<n.length&&Qr(n.slice(e+1,e+3))){e+=2;continue}return!1}return!0}function W_(n){let e=-1,t=0,i=-1,r=0;for(let a=0;a<n.length;a++)n[a]==="0"?(i===-1&&(i=a),r++,r>t&&(t=r,e=i)):(i=-1,r=0);if(t<2)return n.join(":");let s=n.slice(0,e).join(":"),o=n.slice(e+t).join(":");return s+"::"+o}function r1(n){let e=n.indexOf("::");if(e!==-1&&n.indexOf("::",e+1)!==-1)return;let t=e===-1?n.split(":"):n.slice(0,e).split(":"),i=e===-1?[]:n.slice(e+2).split(":");e!==-1&&(t.length===1&&t[0]===""&&(t.length=0),i.length===1&&i[0]===""&&(i.length=0));let r=t.concat(i),s=0;for(let a=0;a<r.length;a++){let c=r[a];if(c==="")return;if(c.indexOf(".")!==-1){if(a!==r.length-1||e!==-1&&i.length===0||!nf(c))return;s+=2;continue}if(!QA(c))return;r[a]=parseInt(c,16).toString(16),s++}if(e===-1)return s!==8?void 0:W_(r);if(s>=8)return;let o=r.slice(0,t.length);for(let a=s;a<8;a++)o.push("0");for(let a=t.length;a<r.length;a++)o.push(r[a]);return W_(o)}function tf(n){let e=n[0]==="["&&n[n.length-1]==="]";if((n[0]==="["||n[n.length-1]==="]")&&!e)return{host:n,isIPV6:!1,error:!0};let i=e?n.slice(1,-1):n;if(e&&e1(i))return i=i.toLowerCase(),{host:`[${i}]`,escapedHost:i,isIPV6:!1,isIPVFuture:!0};if(s1(i,":")<2)return{host:n,isIPV6:!1,error:e};let r="",s=i.indexOf("%");if(s!==-1){let a=i.slice(s,s+3).toLowerCase()==="%25"?3:1;if(r=i.slice(s+a),!i1(r))return{host:n,isIPV6:!1,error:!0};i=i.slice(0,s)}let o=r1(i);return o===void 0?{host:n,isIPV6:!1,error:!0}:{host:o+(r?"%"+r:""),escapedHost:o+(r?"%25"+r:""),isIPV6:!0}}function s1(n,e){let t=0;for(let i=0;i<n.length;i++)n[i]===e&&t++;return t}function X_(n){let e=n,t=[],i=-1,r=0;for(;r=e.length;){if(r===1){if(e===".")break;if(e==="/"){t.push("/");break}else{t.push(e);break}}else if(r===2){if(e[0]==="."){if(e[1]===".")break;if(e[1]==="/"){e=e.slice(2);continue}}else if(e[0]==="/"&&(e[1]==="."||e[1]==="/")){t.push("/");break}}else if(r===3&&e==="/.."){t.length!==0&&t.pop(),t.push("/");break}if(e[0]==="."){if(e[1]==="."){if(e[2]==="/"){e=e.slice(3);continue}}else if(e[1]==="/"){e=e.slice(2);continue}}else if(e[0]==="/"&&e[1]==="."){if(e[2]==="/"){e=e.slice(2);continue}else if(e[2]==="."&&e[3]==="/"){e=e.slice(3),t.length!==0&&t.pop();continue}}if((i=e.indexOf("/",1))===-1){t.push(e);break}else t.push(e.slice(0,i)),e=e.slice(i)}return t.join("")}function o1(n){if(n===""||n[0]==="/")return X_(n);let e=n.split("/"),t=e.length-1,i=[],r=!1;for(let s=0;s<=t;s++){let o=e[s];o==="."||o===".."?(o===".."&&(i.length!==0&&i[i.length-1]!==".."?i.pop():i.push("..")),r=s===t):i.push(o)}return r&&i[i.length-1]!==".."&&i.push(""),(i.length===0||i[0]===""||i[0].includes(":"))&&i.unshift("."),i.join("/")}var a1={"@":"%40","/":"%2F","?":"%3F","#":"%23",":":"%3A"},c1=/[@/?#:]/g,l1=/[@/?#]/g;function j_(n,e){let t=e?l1:c1;return t.lastIndex=0,n.replace(t,i=>a1[i])}function Y_(n,e=!1){if(n.indexOf("%")===-1)return n;let t="";for(let i=0;i<n.length;i++){if(n[i]==="%"&&i+2<n.length){let r=n.slice(i+1,i+3);if(Qr(r)){let s=r.toUpperCase(),o=String.fromCharCode(parseInt(s,16));e&&rf(o)?t+=o:t+="%"+s,i+=2;continue}}t+=n[i]}return t}function u1(n){let e="";for(let t=0;t<n.length;t++){let i=n[t];if(i==="%"&&t+2<n.length){let r=n.slice(t+1,t+3);if(Qr(r)){let s=r.toUpperCase(),o=String.fromCharCode(parseInt(s,16));o!=="."&&rf(o)?e+=o:e+="%"+s,t+=2;continue}}if(q_(i))e+=i;else{let r=n.charCodeAt(t);if(r<128)e+=K_(r)?i:Mn[r];else if(r<55296||r>57343)e+=sn(r);else if(r<=56319&&t+1<n.length){let s=n.charCodeAt(t+1);s>=56320&&s<=57343?(e+=sn(65536+(r-55296<<10)+(s-56320)),t++):e+=sn(65533)}else e+=sn(65533)}}return e}function h1(n,e=!1){let t="",i=e&&n[0]!=="/";for(let r=0;r<n.length;r++){let s=n[r];if(s==="%"&&r+2<n.length){let o=n.slice(r+1,r+3);if(Qr(o)){t+="%"+o.toUpperCase(),r+=2;continue}}if(s==="/"&&(i=!1),q_(s)&&(s!==":"||!i))t+=s;else{let o=n.charCodeAt(r);if(o<128)t+=Mn[o];else if(o<55296||o>57343)t+=sn(o);else if(o<=56319&&r+1<n.length){let a=n.charCodeAt(r+1);a>=56320&&a<=57343?(t+=sn(65536+(o-55296<<10)+(a-56320)),r++):t+=sn(65533)}else t+=sn(65533)}}return t}function of(n,e){let t="";for(let i=0;i<n.length;i++){let r=n[i];if(r==="%"&&i+2<n.length){let s=n.slice(i+1,i+3);if(Qr(s)){t+="%"+s.toUpperCase(),i+=2;continue}}if(e(r))t+=r;else{let s=n.charCodeAt(i);if(s<128)t+=Mn[s];else if(s<55296||s>57343)t+=sn(s);else if(s<=56319&&i+1<n.length){let o=n.charCodeAt(i+1);o>=56320&&o<=57343?(t+=sn(65536+(s-55296<<10)+(o-56320)),i++):t+=sn(65533)}else t+=sn(65533)}}return t}function Z_(n){return of(n,KA)}function d1(n){return of(n,sf)}function f1(n){return of(n,sf)}function K_(n){return n>=48&&n<=57||n>=65&&n<=90||n>=97&&n<=122||n===42||n===43||n===45||n===46||n===47||n===64||n===95}function p1(n){let e="";for(let t=0;t<n.length;t++){let i=n[t];if(i==="%"&&t+2<n.length){let r=n.slice(t+1,t+3);if(Qr(r)){let s=r.toUpperCase(),o=String.fromCharCode(parseInt(s,16));rf(o)?e+=o:e+="%"+s,t+=2;continue}}if(sf(i))e+=i;else{let r=n.charCodeAt(t);if(r<128)e+=K_(r)?i:Mn[r];else if(r<55296||r>57343)e+=sn(r);else if(r<=56319&&t+1<n.length){let s=n.charCodeAt(t+1);s>=56320&&s<=57343?(e+=sn(65536+(r-55296<<10)+(s-56320)),t++):e+=sn(65533)}else e+=sn(65533)}}return e}function m1(n){let e="";for(let t=0;t<n.length;t++){if(n[t]==="%"&&t+2<n.length){let i=n.slice(t+1,t+3);if(Qr(i)){e+="%"+i.toUpperCase(),t+=2;continue}}e+=escape(n[t])}return e}function g1(n){let e=[];if(n.userinfo!==void 0&&(e.push(Z_(n.userinfo)),e.push("@")),n.host!==void 0){let t=n.host;if(!nf(t)){let i=tf(t);i.isIPV6!==!0&&i.isIPVFuture!==!0&&(t=Y_(t,!0),i=tf(t)),i.isIPV6===!0||i.isIPVFuture===!0?t=`[${i.escapedHost}]`:t=j_(t,!1)}e.push(t)}if(typeof n.port=="number"||typeof n.port=="string"){let t=String(n.port);if(!ZA(t))throw new TypeError("URI port is malformed.");e.push(":"),e.push(t)}return e.length?e.join(""):void 0}J_.exports={nonSimpleDomain:n1,recomposeAuthority:g1,reescapeHostDelimiters:j_,normalizePercentEncoding:Y_,normalizePathEncoding:u1,serializePathEncoding:h1,normalizeQueryFragmentEncoding:p1,encodeUserinfo:Z_,encodeQuery:d1,encodeFragment:f1,escapePreservingEscapes:m1,removeDotSegments:X_,removeDotSegmentsRelative:o1,isIPv4:nf,isUUID:YA,normalizeIPv6:tf,stringArrayToHexStripped:JA}});var i0=ne((jL,n0)=>{"use strict";var{isUUID:_1}=af(),y1=/^([\da-z][\d\-a-z]{0,31}):((?:[\w!$'()*+,\-./:;=@]|%[\da-f]{2})+)$/iu,v1=["http","https","ws","wss","urn","urn:uuid"];function x1(n){return v1.indexOf(n)!==-1}function cf(n){return n.secure===!0?!0:n.secure===!1?!1:n.scheme?n.scheme.length===3&&(n.scheme[0]==="w"||n.scheme[0]==="W")&&(n.scheme[1]==="s"||n.scheme[1]==="S")&&(n.scheme[2]==="s"||n.scheme[2]==="S"):!1}function Q_(n){return n.host||(n.error=n.error||"HTTP URIs must have a host."),n}function e0(n){let e=String(n.scheme).toLowerCase()==="https";return(n.port===(e?443:80)||n.port==="")&&(n.port=void 0),n.path||(n.path="/"),n}function b1(n){return n.secure=cf(n),n.resourceName=(n.path||"/")+(n.query?"?"+n.query:""),n.path=void 0,n.query=void 0,n}function S1(n){if((n.port===(cf(n)?443:80)||n.port==="")&&(n.port=void 0),typeof n.secure=="boolean"&&(n.scheme=n.secure?"wss":"ws",n.secure=void 0),n.resourceName){let e=n.resourceName.indexOf("?"),t=e===-1?n.resourceName:n.resourceName.slice(0,e);n.path=t&&t!=="/"?t:void 0,n.query=e===-1?void 0:n.resourceName.slice(e+1),n.resourceName=void 0}return n.fragment=void 0,n}function M1(n,e){if(!n.path)return n.error="URN can not be parsed",n;let t=n.path.match(y1);if(t&&t[0]===n.path){let i=e.scheme||n.scheme||"urn";n.nid=t[1].toLowerCase(),n.nss=t[2];let r=`${i}:${e.nid||n.nid}`,s=lf(r);n.path=void 0,s&&(n=s.parse(n,e))}else n.error=n.error||"URN can not be parsed.";return n}function E1(n,e){if(n.nid===void 0)throw new Error("URN without nid cannot be serialized");let t=e.scheme||n.scheme||"urn",i=n.nid.toLowerCase(),r=`${t}:${e.nid||i}`,s=lf(r);s&&(n=s.serialize(n,e));let o=n,a=n.nss;return o.path=`${i||e.nid}:${a}`,e.skipEscape=!0,o}function w1(n,e){let t=n;return t.uuid=t.nss,t.nss=void 0,!e.tolerant&&(!t.uuid||!_1(t.uuid))&&(t.error=t.error||"UUID is not valid."),t}function T1(n){let e=n;return e.nss=(n.uuid||"").toLowerCase(),e}var t0={scheme:"http",domainHost:!0,parse:Q_,serialize:e0},A1={scheme:"https",domainHost:t0.domainHost,parse:Q_,serialize:e0},du={scheme:"ws",domainHost:!0,parse:b1,serialize:S1},R1={scheme:"wss",domainHost:du.domainHost,parse:du.parse,serialize:du.serialize},C1={scheme:"urn",parse:M1,serialize:E1,skipNormalize:!0},P1={scheme:"urn:uuid",parse:w1,serialize:T1,skipNormalize:!0},fu={http:t0,https:A1,ws:du,wss:R1,urn:C1,"urn:uuid":P1};Object.setPrototypeOf(fu,null);function lf(n){return n&&(fu[n]||fu[n.toLowerCase()])||void 0}n0.exports={wsIsSecure:cf,SCHEMES:fu,isValidSchemeName:x1,getSchemeHandler:lf}});var y0=ne((YL,yu)=>{"use strict";var{normalizeIPv6:c0,removeDotSegments:Ea,removeDotSegmentsRelative:l0,recomposeAuthority:I1,normalizePercentEncoding:uf,normalizePathEncoding:D1,serializePathEncoding:r0,normalizeQueryFragmentEncoding:s0,encodeQuery:N1,encodeFragment:L1,reescapeHostDelimiters:U1,isIPv4:u0,nonSimpleDomain:O1}=af(),{SCHEMES:h0,getSchemeHandler:hf}=i0(),d0=/^[A-Za-z][A-Za-z0-9+.-]*$/u,f0="URI scheme is malformed.",pu="URI host is malformed.",F1=/[\0-\x20"#/:<>?@[\\\]^`{|}\x7F]/u;function o0(n){let e=String(n);if(!d0.test(e))throw new TypeError(f0);return e}function k1(n,e){return typeof n=="string"?n=X1(n,e):typeof n=="object"&&(n=gu(es(n,e),e)),n}function B1(n,e,t){let i=t?Object.assign({scheme:"null"},t):{scheme:"null"},{parsed:r,malformedAuthorityOrPort:s,malformedPercentEncoding:o,malformedSchemeSpecific:a,malformedHost:c,malformedScheme:l}=mu(n,i),{parsed:u,malformedAuthorityOrPort:d,malformedPercentEncoding:f,malformedSchemeSpecific:p,malformedHost:_,malformedScheme:g}=mu(e,i);if(s||d||o||f||a||p||c||_||l||g)throw new Error(r.error||u.error||"URI is malformed.");let m=p0(r,u,i,!0),h=hf(t&&t.scheme||m.scheme),y=m.host,x=y!==void 0&&y!==""&&(u0(y)||c0(y).isIPV6);if(g0(m,t||{},h,x))throw new Error(pu);m0(m,t||{},h,x);let v=y&&y.indexOf("%")!==-1&&!new RegExp("\\P{ASCII}","u").test(y);if(m.error&&!v)throw new Error(m.error);return i.skipEscape=!0,es(m,i)}function p0(n,e,t,i){let r={};if(i||(n=gu(es(n,t),t),e=gu(es(e,t),t)),t=t||{},!t.tolerant&&e.scheme)r.scheme=e.scheme,r.userinfo=e.userinfo,r.host=e.host,r.port=e.port,r.path=Ea(e.path||""),r.query=e.query;else{if(e.userinfo!==void 0||e.host!==void 0||e.port!==void 0)r.userinfo=e.userinfo,r.host=e.host,r.port=e.port,r.path=Ea(e.path||""),r.query=e.query;else{if(!e.path)r.path=n.path,e.query!==void 0?r.query=e.query:r.query=n.query;else{if(e.path[0]==="/")r.path=Ea(e.path);else{let s=n.userinfo!==void 0||n.host!==void 0||n.port!==void 0;s&&!n.path?r.path="/"+e.path:n.path?r.path=n.path.slice(0,n.path.lastIndexOf("/")+1)+e.path:r.path=e.path,r.path=n.scheme===void 0&&!s&&r.path[0]!=="/"?l0(r.path):Ea(r.path)}r.query=e.query}r.userinfo=n.userinfo,r.host=n.host,r.port=n.port}r.scheme=n.scheme}return r.fragment=e.fragment,r}function z1(n,e,t){let i=a0(n,t),r=a0(e,t);return i!==void 0&&r!==void 0&&i===r}function es(n,e){let t={host:n.host,scheme:n.scheme,userinfo:n.userinfo,port:n.port,path:n.path,query:n.query,nid:n.nid,nss:n.nss,uuid:n.uuid,fragment:n.fragment,reference:n.reference,resourceName:n.resourceName,secure:n.secure,error:""},i=Object.assign({},e),r=[];t.scheme&&(t.scheme=o0(t.scheme));let s=hf(i.scheme||t.scheme);s&&s.serialize&&s.serialize(t,i);let o=t.userinfo!==void 0||t.host!==void 0||t.port!==void 0,a=(t.scheme===void 0||i.reference==="suffix")&&!o,c=!i.skipEscape&&a;t.path!==void 0&&(i.skipEscape?t.path=uf(t.path):t.path=r0(t.path,c)),i.reference!=="suffix"&&t.scheme&&(t.scheme=o0(t.scheme),r.push(t.scheme,":"));let l=I1(t);if(l!==void 0&&(i.reference!=="suffix"&&r.push("//"),r.push(l),t.path&&t.path[0]!=="/"&&r.push("/")),t.path!==void 0){let u=t.path;!i.absolutePath&&(!s||!s.absolutePath)&&(u=a&&u[0]!=="/"?l0(u):Ea(u)),a&&(u=r0(u,!0)),l===void 0&&u[0]==="/"&&u[1]==="/"&&(u="/%2F"+u.slice(2)),r.push(u)}return t.query!==void 0&&r.push("?",N1(t.query)),t.fragment!==void 0&&r.push("#",L1(t.fragment)),r.join("")}var V1=/^(?:([^#/:?]+):)?(?:\/\/((?:([^#/?@]*)@)?(\[[^#/?\]]+\]|[^#/:?]*)(?::(\d*))?))?([^#?]*)(?:\?([^#]*))?(?:#((?:.|[\n\r])*))?/u,$1=/^(?:[^#/:?]+:)?\/\/([^/?#]*)/,H1=/^(?:[^#/:?]+:)?([/\\\t\n\r]*)/;function G1(n,e){if(e[2]!==void 0&&n.path&&n.path[0]!=="/")return'URI path must start with "/" when authority is present.';if(typeof n.port=="number"&&(n.port<0||n.port>65535))return"URI port is malformed."}function Ma(n){if(n===void 0)return!1;let e=n.indexOf("%");for(;e!==-1;){if(e+2>=n.length||!/^[\da-f]{2}$/iu.test(n.slice(e+1,e+3)))return!0;e=n.indexOf("%",e+3)}return!1}function _u(n){return n[0]==="["&&n[n.length-1]==="]"}function W1(n){let e=n[4];return Ma(n[3])||e!==void 0&&!_u(e)&&Ma(e)||Ma(n[6])||Ma(n[7])||Ma(n[8])}function m0(n,e,t,i){if(g0(n,e,t,i))return n.error=n.error||pu,!0;if(!e.unicodeSupport&&(!t||!t.unicodeSupport)&&n.host&&!_u(n.host)&&(e.domainHost||t&&t.domainHost)&&i===!1&&O1(n.host)){let r;try{r=new URL("http://"+n.host)}catch(s){return n.error=n.error||"Host's domain name can not be converted to ASCII: "+s,!0}if(!q1(r))return n.error=n.error||pu,!0;n.host=r.hostname}return!1}function g0(n,e,t,i){return!!(n.host&&i===!1&&!_u(n.host)&&(e.domainHost||t&&t.domainHost)&&F1.test(n.host))}function q1(n){return n.username===""&&n.password===""&&n.port===""&&n.pathname==="/"&&n.search===""&&n.hash===""&&n.hostname!==""}function mu(n,e){let t=Object.assign({},e),i={scheme:void 0,userinfo:void 0,host:"",port:void 0,path:"",query:void 0,fragment:void 0},r=!1,s=!1,o=!1,a=!1,c=!1,l=!1,u=!1;t.reference==="suffix"&&(t.scheme?n=t.scheme+":"+n:n="//"+n);let d=n.match($1);d!==null&&d[1].indexOf("\\")!==-1&&(i.error="URI authority must not contain a literal backslash.",r=!0);let f=n.match(H1);if(f!==null){let _=f[1],g=_.replace(/[\t\n\r]/g,"");g.length>=2&&(g.slice(0,2)!=="//"?(i.error=i.error||"URI authority must not contain a literal backslash.",r=!0):_.length!==g.length&&(i.error=i.error||"URI authority introducer must not contain whitespace.",r=!0))}let p=n.match(V1);if(p){i.scheme=p[1],i.userinfo=p[3],i.host=p[4],i.port=parseInt(p[5],10),i.path=p[6]||"",i.query=p[7],i.fragment=p[8],i.scheme!==void 0&&(d0.test(i.scheme)?i.scheme=i.scheme.toLowerCase():(i.error=i.error||f0,l=!0)),s=W1(p),s&&(i.error=i.error||"URI contains malformed percent-encoding."),isNaN(i.port)&&(i.port=p[5]);let _=G1(i,p);if(_!==void 0&&(i.error=i.error||_,r=!0),i.host)if(u0(i.host)===!1){let h=_u(i.host),y=i.host.indexOf("[")!==-1||i.host.indexOf("]")!==-1,x=c0(i.host);u=x.isIPV6||x.isIPVFuture===!0,c=y&&(!h||x.error===!0),i.host=u?x.host:x.host.toLowerCase(),c&&(i.error=i.error||pu,r=!0)}else u=!0;i.scheme===void 0&&i.userinfo===void 0&&i.host===void 0&&i.port===void 0&&i.query===void 0&&!i.path?i.reference="same-document":i.scheme===void 0?i.reference="relative":i.fragment===void 0?i.reference="absolute":i.reference="uri",t.reference&&t.reference!=="suffix"&&t.reference!==i.reference&&(i.error=i.error||"URI is not a "+t.reference+" reference.");let g=hf(t.scheme||i.scheme);if(c||(a=m0(i,t,g,u)),n.indexOf("%")!==-1&&i.host!==void 0&&!c){let m=u?i.host:uf(i.host,!0);u||(m=uf(m.toLowerCase())),i.host=u||t.scheme!=="null"?U1(m,u):m}(!g||g&&!g.skipNormalize)&&(i.path&&(i.path=D1(i.path)),i.query&&(i.query=s0(i.query)),i.fragment&&(i.fragment=s0(i.fragment))),g&&g.parse&&(g.parse(i,t),g===h0.urn&&i.nid===void 0&&(o=!0))}else i.error=i.error||"URI can not be parsed.";return{parsed:i,malformedAuthorityOrPort:r,malformedPercentEncoding:s,malformedSchemeSpecific:o,malformedHost:a,malformedScheme:l}}function gu(n,e){return mu(n,e).parsed}function X1(n,e){return _0(n,e).normalized}function _0(n,e){let{parsed:t,malformedAuthorityOrPort:i,malformedPercentEncoding:r,malformedSchemeSpecific:s,malformedHost:o,malformedScheme:a}=mu(n,e);return{normalized:i||r||s||o||a?n:es(t,e),malformedAuthorityOrPort:i,malformedPercentEncoding:r,malformedSchemeSpecific:s,malformedHost:o,malformedScheme:a}}function a0(n,e){if(typeof n!="string"&&typeof n!="object")return;let t;try{t=typeof n=="string"?n:es(n,e)}catch{return}let{normalized:i,malformedAuthorityOrPort:r,malformedPercentEncoding:s,malformedSchemeSpecific:o,malformedHost:a,malformedScheme:c}=_0(t,e);return r||s||o||a||c?void 0:i}var df={SCHEMES:h0,normalize:k1,resolve:B1,resolveComponent:p0,equal:z1,serialize:es,parse:gu};yu.exports=df;yu.exports.default=df;yu.exports.fastUri=df});var x0=ne(ff=>{"use strict";Object.defineProperty(ff,"__esModule",{value:!0});var v0=y0();v0.code='require("ajv/dist/runtime/uri").default';ff.default=v0});var R0=ne(Xt=>{"use strict";Object.defineProperty(Xt,"__esModule",{value:!0});Xt.CodeGen=Xt.Name=Xt.nil=Xt.stringify=Xt.str=Xt._=Xt.KeywordCxt=void 0;var j1=xa();Object.defineProperty(Xt,"KeywordCxt",{enumerable:!0,get:function(){return j1.KeywordCxt}});var eo=Ve();Object.defineProperty(Xt,"_",{enumerable:!0,get:function(){return eo._}});Object.defineProperty(Xt,"str",{enumerable:!0,get:function(){return eo.str}});Object.defineProperty(Xt,"stringify",{enumerable:!0,get:function(){return eo.stringify}});Object.defineProperty(Xt,"nil",{enumerable:!0,get:function(){return eo.nil}});Object.defineProperty(Xt,"Name",{enumerable:!0,get:function(){return eo.Name}});Object.defineProperty(Xt,"CodeGen",{enumerable:!0,get:function(){return eo.CodeGen}});var Y1=uu(),w0=ba(),Z1=Ud(),wa=Sa(),K1=Ve(),Ta=_a(),vu=ga(),mf=Ze(),b0=G_(),J1=x0(),T0=(n,e)=>new RegExp(n,e);T0.code="new RegExp";var Q1=["removeAdditional","useDefaults","coerceTypes"],eR=new Set(["validate","serialize","parse","wrapper","root","schema","keyword","pattern","formats","validate$data","func","obj","Error"]),tR={errorDataPath:"",format:"`validateFormats: false` can be used instead.",nullable:'"nullable" keyword is supported by default.',jsonPointers:"Deprecated jsPropertySyntax can be used instead.",extendRefs:"Deprecated ignoreKeywordsWithRef can be used instead.",missingRefs:"Pass empty schema with $id that should be ignored to ajv.addSchema.",processCode:"Use option `code: {process: (code, schemaEnv: object) => string}`",sourceCode:"Use option `code: {source: true}`",strictDefaults:"It is default now, see option `strict`.",strictKeywords:"It is default now, see option `strict`.",uniqueItems:'"uniqueItems" keyword is always validated.',unknownFormats:"Disable strict mode or pass `true` to `ajv.addFormat` (or `formats` option).",cache:"Map is used as cache, schema object as key.",serialize:"Map is used as cache, schema object as key.",ajvErrors:"It is default now."},nR={ignoreKeywordsWithRef:"",jsPropertySyntax:"",unicode:'"minLength"/"maxLength" account for unicode characters by default.'},S0=200;function iR(n){var e,t,i,r,s,o,a,c,l,u,d,f,p,_,g,m,h,y,x,v,w,A,C,N,S;let E=n.strict,P=(e=n.code)===null||e===void 0?void 0:e.optimize,F=P===!0||P===void 0?1:P||0,z=(i=(t=n.code)===null||t===void 0?void 0:t.regExp)!==null&&i!==void 0?i:T0,G=(r=n.uriResolver)!==null&&r!==void 0?r:J1.default;return{strictSchema:(o=(s=n.strictSchema)!==null&&s!==void 0?s:E)!==null&&o!==void 0?o:!0,strictNumbers:(c=(a=n.strictNumbers)!==null&&a!==void 0?a:E)!==null&&c!==void 0?c:!0,strictTypes:(u=(l=n.strictTypes)!==null&&l!==void 0?l:E)!==null&&u!==void 0?u:"log",strictTuples:(f=(d=n.strictTuples)!==null&&d!==void 0?d:E)!==null&&f!==void 0?f:"log",strictRequired:(_=(p=n.strictRequired)!==null&&p!==void 0?p:E)!==null&&_!==void 0?_:!1,code:n.code?{...n.code,optimize:F,regExp:z}:{optimize:F,regExp:z},loopRequired:(g=n.loopRequired)!==null&&g!==void 0?g:S0,loopEnum:(m=n.loopEnum)!==null&&m!==void 0?m:S0,meta:(h=n.meta)!==null&&h!==void 0?h:!0,messages:(y=n.messages)!==null&&y!==void 0?y:!0,inlineRefs:(x=n.inlineRefs)!==null&&x!==void 0?x:!0,schemaId:(v=n.schemaId)!==null&&v!==void 0?v:"$id",addUsedSchema:(w=n.addUsedSchema)!==null&&w!==void 0?w:!0,validateSchema:(A=n.validateSchema)!==null&&A!==void 0?A:!0,validateFormats:(C=n.validateFormats)!==null&&C!==void 0?C:!0,unicodeRegExp:(N=n.unicodeRegExp)!==null&&N!==void 0?N:!0,int32range:(S=n.int32range)!==null&&S!==void 0?S:!0,uriResolver:G}}var Aa=class{constructor(e={}){this.schemas={},this.refs={},this.formats={},this._compilations=new Set,this._loading={},this._cache=new Map,e=this.opts={...e,...iR(e)};let{es5:t,lines:i}=this.opts.code;this.scope=new K1.ValueScope({scope:{},prefixes:eR,es5:t,lines:i}),this.logger=lR(e.logger);let r=e.validateFormats;e.validateFormats=!1,this.RULES=(0,Z1.getRules)(),M0.call(this,tR,e,"NOT SUPPORTED"),M0.call(this,nR,e,"DEPRECATED","warn"),this._metaOpts=aR.call(this),e.formats&&sR.call(this),this._addVocabularies(),this._addDefaultMetaSchema(),e.keywords&&oR.call(this,e.keywords),typeof e.meta=="object"&&this.addMetaSchema(e.meta),rR.call(this),e.validateFormats=r}_addVocabularies(){this.addKeyword("$async")}_addDefaultMetaSchema(){let{$data:e,meta:t,schemaId:i}=this.opts,r=b0;i==="id"&&(r={...b0},r.id=r.$id,delete r.$id),t&&e&&this.addMetaSchema(r,r[i],!1)}defaultMeta(){let{meta:e,schemaId:t}=this.opts;return this.opts.defaultMeta=typeof e=="object"?e[t]||e:void 0}validate(e,t){let i;if(typeof e=="string"){if(i=this.getSchema(e),!i)throw new Error(`no schema with key or ref "${e}"`)}else i=this.compile(e);let r=i(t);return"$async"in i||(this.errors=i.errors),r}compile(e,t){let i=this._addSchema(e,t);return i.validate||this._compileSchemaEnv(i)}compileAsync(e,t){if(typeof this.opts.loadSchema!="function")throw new Error("options.loadSchema should be a function");let{loadSchema:i}=this.opts;return r.call(this,e,t);async function r(u,d){await s.call(this,u.$schema);let f=this._addSchema(u,d);return f.validate||o.call(this,f)}async function s(u){u&&!this.getSchema(u)&&await r.call(this,{$ref:u},!0)}async function o(u){try{return this._compileSchemaEnv(u)}catch(d){if(!(d instanceof w0.default))throw d;return a.call(this,d),await c.call(this,d.missingSchema),o.call(this,u)}}function a({missingSchema:u,missingRef:d}){if(this.refs[u])throw new Error(`AnySchema ${u} is loaded but ${d} cannot be resolved`)}async function c(u){let d=await l.call(this,u);this.refs[u]||await s.call(this,d.$schema),this.refs[u]||this.addSchema(d,u,t)}async function l(u){let d=this._loading[u];if(d)return d;try{return await(this._loading[u]=i(u))}finally{delete this._loading[u]}}}addSchema(e,t,i,r=this.opts.validateSchema){if(Array.isArray(e)){for(let o of e)this.addSchema(o,void 0,i,r);return this}let s;if(typeof e=="object"){let{schemaId:o}=this.opts;if(s=e[o],s!==void 0&&typeof s!="string")throw new Error(`schema ${o} must be string`)}return t=(0,Ta.normalizeId)(t||s),this._checkUnique(t),this.schemas[t]=this._addSchema(e,i,t,r,!0),this}addMetaSchema(e,t,i=this.opts.validateSchema){return this.addSchema(e,t,!0,i),this}validateSchema(e,t){if(typeof e=="boolean")return!0;let i;if(i=e.$schema,i!==void 0&&typeof i!="string")throw new Error("$schema must be a string");if(i=i||this.opts.defaultMeta||this.defaultMeta(),!i)return this.logger.warn("meta-schema not available"),this.errors=null,!0;let r=this.validate(i,e);if(!r&&t){let s="schema is invalid: "+this.errorsText();if(this.opts.validateSchema==="log")this.logger.error(s);else throw new Error(s)}return r}getSchema(e){let t;for(;typeof(t=E0.call(this,e))=="string";)e=t;if(t===void 0){let{schemaId:i}=this.opts,r=new wa.SchemaEnv({schema:{},schemaId:i});if(t=wa.resolveSchema.call(this,r,e),!t)return;this.refs[e]=t}return t.validate||this._compileSchemaEnv(t)}removeSchema(e){if(e instanceof RegExp)return this._removeAllSchemas(this.schemas,e),this._removeAllSchemas(this.refs,e),this;switch(typeof e){case"undefined":return this._removeAllSchemas(this.schemas),this._removeAllSchemas(this.refs),this._cache.clear(),this;case"string":{let t=E0.call(this,e);return typeof t=="object"&&this._cache.delete(t.schema),delete this.schemas[e],delete this.refs[e],this}case"object":{let t=e;this._cache.delete(t);let i=e[this.opts.schemaId];return i&&(i=(0,Ta.normalizeId)(i),delete this.schemas[i],delete this.refs[i]),this}default:throw new Error("ajv.removeSchema: invalid parameter")}}addVocabulary(e){for(let t of e)this.addKeyword(t);return this}addKeyword(e,t){let i;if(typeof e=="string")i=e,typeof t=="object"&&(this.logger.warn("these parameters are deprecated, see docs for addKeyword"),t.keyword=i);else if(typeof e=="object"&&t===void 0){if(t=e,i=t.keyword,Array.isArray(i)&&!i.length)throw new Error("addKeywords: keyword must be string or non-empty array")}else throw new Error("invalid addKeywords parameters");if(hR.call(this,i,t),!t)return(0,mf.eachItem)(i,s=>pf.call(this,s)),this;fR.call(this,t);let r={...t,type:(0,vu.getJSONTypes)(t.type),schemaType:(0,vu.getJSONTypes)(t.schemaType)};return(0,mf.eachItem)(i,r.type.length===0?s=>pf.call(this,s,r):s=>r.type.forEach(o=>pf.call(this,s,r,o))),this}getKeyword(e){let t=this.RULES.all[e];return typeof t=="object"?t.definition:!!t}removeKeyword(e){let{RULES:t}=this;delete t.keywords[e],delete t.all[e];for(let i of t.rules){let r=i.rules.findIndex(s=>s.keyword===e);r>=0&&i.rules.splice(r,1)}return this}addFormat(e,t){return typeof t=="string"&&(t=new RegExp(t)),this.formats[e]=t,this}errorsText(e=this.errors,{separator:t=", ",dataVar:i="data"}={}){return!e||e.length===0?"No errors":e.map(r=>`${i}${r.instancePath} ${r.message}`).reduce((r,s)=>r+t+s)}$dataMetaSchema(e,t){let i=this.RULES.all;e=JSON.parse(JSON.stringify(e));for(let r of t){let s=r.split("/").slice(1),o=e;for(let a of s)o=o[a];for(let a in i){let c=i[a];if(typeof c!="object")continue;let{$data:l}=c.definition,u=o[a];l&&u&&(o[a]=A0(u))}}return e}_removeAllSchemas(e,t){for(let i in e){let r=e[i];(!t||t.test(i))&&(typeof r=="string"?delete e[i]:r&&!r.meta&&(this._cache.delete(r.schema),delete e[i]))}}_addSchema(e,t,i,r=this.opts.validateSchema,s=this.opts.addUsedSchema){let o,{schemaId:a}=this.opts;if(typeof e=="object")o=e[a];else{if(this.opts.jtd)throw new Error("schema must be object");if(typeof e!="boolean")throw new Error("schema must be object or boolean")}let c=this._cache.get(e);if(c!==void 0)return c;i=(0,Ta.normalizeId)(o||i);let l=Ta.getSchemaRefs.call(this,e,i);return c=new wa.SchemaEnv({schema:e,schemaId:a,meta:t,baseId:i,localRefs:l}),this._cache.set(c.schema,c),s&&!i.startsWith("#")&&(i&&this._checkUnique(i),this.refs[i]=c),r&&this.validateSchema(e,!0),c}_checkUnique(e){if(this.schemas[e]||this.refs[e])throw new Error(`schema with key or id "${e}" already exists`)}_compileSchemaEnv(e){if(e.meta?this._compileMetaSchema(e):wa.compileSchema.call(this,e),!e.validate)throw new Error("ajv implementation error");return e.validate}_compileMetaSchema(e){let t=this.opts;this.opts=this._metaOpts;try{wa.compileSchema.call(this,e)}finally{this.opts=t}}};Aa.ValidationError=Y1.default;Aa.MissingRefError=w0.default;Xt.default=Aa;function M0(n,e,t,i="error"){for(let r in n){let s=r;s in e&&this.logger[i](`${t}: option ${r}. ${n[s]}`)}}function E0(n){return n=(0,Ta.normalizeId)(n),this.schemas[n]||this.refs[n]}function rR(){let n=this.opts.schemas;if(n)if(Array.isArray(n))this.addSchema(n);else for(let e in n)this.addSchema(n[e],e)}function sR(){for(let n in this.opts.formats){let e=this.opts.formats[n];e&&this.addFormat(n,e)}}function oR(n){if(Array.isArray(n)){this.addVocabulary(n);return}this.logger.warn("keywords option as map is deprecated, pass array");for(let e in n){let t=n[e];t.keyword||(t.keyword=e),this.addKeyword(t)}}function aR(){let n={...this.opts};for(let e of Q1)delete n[e];return n}var cR={log(){},warn(){},error(){}};function lR(n){if(n===!1)return cR;if(n===void 0)return console;if(n.log&&n.warn&&n.error)return n;throw new Error("logger must implement log, warn and error methods")}var uR=/^[a-z_$][a-z0-9_$:-]*$/i;function hR(n,e){let{RULES:t}=this;if((0,mf.eachItem)(n,i=>{if(t.keywords[i])throw new Error(`Keyword ${i} is already defined`);if(!uR.test(i))throw new Error(`Keyword ${i} has invalid name`)}),!!e&&e.$data&&!("code"in e||"validate"in e))throw new Error('$data keyword must have "code" or "validate" function')}function pf(n,e,t){var i;let r=e?.post;if(t&&r)throw new Error('keyword with "post" flag cannot have "type"');let{RULES:s}=this,o=r?s.post:s.rules.find(({type:c})=>c===t);if(o||(o={type:t,rules:[]},s.rules.push(o)),s.keywords[n]=!0,!e)return;let a={keyword:n,definition:{...e,type:(0,vu.getJSONTypes)(e.type),schemaType:(0,vu.getJSONTypes)(e.schemaType)}};e.before?dR.call(this,o,a,e.before):o.rules.push(a),s.all[n]=a,(i=e.implements)===null||i===void 0||i.forEach(c=>this.addKeyword(c))}function dR(n,e,t){let i=n.rules.findIndex(r=>r.keyword===t);i>=0?n.rules.splice(i,0,e):(n.rules.push(e),this.logger.warn(`rule ${t} is not defined`))}function fR(n){let{metaSchema:e}=n;e!==void 0&&(n.$data&&this.opts.$data&&(e=A0(e)),n.validateSchema=this.compile(e,!0))}var pR={$ref:"https://raw.githubusercontent.com/ajv-validator/ajv/master/lib/refs/data.json#"};function A0(n){return{anyOf:[n,pR]}}});var C0=ne(gf=>{"use strict";Object.defineProperty(gf,"__esModule",{value:!0});var mR={keyword:"id",code(){throw new Error('NOT SUPPORTED: keyword "id", use "$id" for schema ID')}};gf.default=mR});var Su=ne(ts=>{"use strict";Object.defineProperty(ts,"__esModule",{value:!0});ts.callRef=ts.getValidate=void 0;var gR=ba(),P0=Gn(),En=Ve(),to=Hn(),I0=Sa(),xu=Ze(),_R={keyword:"$ref",schemaType:"string",code(n){let{gen:e,schema:t,it:i}=n,{baseId:r,schemaEnv:s,validateName:o,opts:a,self:c}=i,{root:l}=s;if((t==="#"||t==="#/")&&r===l.baseId)return d();let u=I0.resolveRef.call(c,l,r,t);if(u===void 0)throw new gR.default(i.opts.uriResolver,r,t);if(u instanceof I0.SchemaEnv)return f(u);return p(u);function d(){if(s===l)return bu(n,o,s,s.$async);let _=e.scopeValue("root",{ref:l});return bu(n,(0,En._)`${_}.validate`,l,l.$async)}function f(_){let g=D0(n,_);bu(n,g,_,_.$async)}function p(_){let g=e.scopeValue("schema",a.code.source===!0?{ref:_,code:(0,En.stringify)(_)}:{ref:_}),m=e.name("valid"),h=n.subschema({schema:_,dataTypes:[],schemaPath:En.nil,topSchemaRef:g,errSchemaPath:t},m);n.mergeEvaluated(h),n.ok(m)}}};function D0(n,e){let{gen:t}=n;return e.validate?t.scopeValue("validate",{ref:e.validate}):(0,En._)`${t.scopeValue("wrapper",{ref:e})}.validate`}ts.getValidate=D0;function bu(n,e,t,i){let{gen:r,it:s}=n,{allErrors:o,schemaEnv:a,opts:c}=s,l=c.passContext?to.default.this:En.nil;i?u():d();function u(){if(!a.$async)throw new Error("async schema referenced by sync schema");let _=r.let("valid");r.try(()=>{r.code((0,En._)`await ${(0,P0.callValidateCode)(n,e,l)}`),p(e),o||r.assign(_,!0)},g=>{r.if((0,En._)`!(${g} instanceof ${s.ValidationError})`,()=>r.throw(g)),f(g),o||r.assign(_,!1)}),n.ok(_)}function d(){n.result((0,P0.callValidateCode)(n,e,l),()=>p(e),()=>f(e))}function f(_){let g=(0,En._)`${_}.errors`;r.assign(to.default.vErrors,(0,En._)`${to.default.vErrors} === null ? ${g} : ${to.default.vErrors}.concat(${g})`),r.assign(to.default.errors,(0,En._)`${to.default.vErrors}.length`)}function p(_){var g;if(!s.opts.unevaluated)return;let m=(g=t?.validate)===null||g===void 0?void 0:g.evaluated;if(s.props!==!0)if(m&&!m.dynamicProps)m.props!==void 0&&(s.props=xu.mergeEvaluated.props(r,m.props,s.props));else{let h=r.var("props",(0,En._)`${_}.evaluated.props`);s.props=xu.mergeEvaluated.props(r,h,s.props,En.Name)}if(s.items!==!0)if(m&&!m.dynamicItems)m.items!==void 0&&(s.items=xu.mergeEvaluated.items(r,m.items,s.items));else{let h=r.var("items",(0,En._)`${_}.evaluated.items`);s.items=xu.mergeEvaluated.items(r,h,s.items,En.Name)}}}ts.callRef=bu;ts.default=_R});var N0=ne(_f=>{"use strict";Object.defineProperty(_f,"__esModule",{value:!0});var yR=C0(),vR=Su(),xR=["$schema","$id","$defs","$vocabulary",{keyword:"$comment"},"definitions",yR.default,vR.default];_f.default=xR});var L0=ne(yf=>{"use strict";Object.defineProperty(yf,"__esModule",{value:!0});var Mu=Ve(),gr=Mu.operators,Eu={maximum:{okStr:"<=",ok:gr.LTE,fail:gr.GT},minimum:{okStr:">=",ok:gr.GTE,fail:gr.LT},exclusiveMaximum:{okStr:"<",ok:gr.LT,fail:gr.GTE},exclusiveMinimum:{okStr:">",ok:gr.GT,fail:gr.LTE}},bR={message:({keyword:n,schemaCode:e})=>(0,Mu.str)`must be ${Eu[n].okStr} ${e}`,params:({keyword:n,schemaCode:e})=>(0,Mu._)`{comparison: ${Eu[n].okStr}, limit: ${e}}`},SR={keyword:Object.keys(Eu),type:"number",schemaType:"number",$data:!0,error:bR,code(n){let{keyword:e,data:t,schemaCode:i}=n;n.fail$data((0,Mu._)`${t} ${Eu[e].fail} ${i} || isNaN(${t})`)}};yf.default=SR});var U0=ne(vf=>{"use strict";Object.defineProperty(vf,"__esModule",{value:!0});var Ra=Ve(),MR={message:({schemaCode:n})=>(0,Ra.str)`must be multiple of ${n}`,params:({schemaCode:n})=>(0,Ra._)`{multipleOf: ${n}}`},ER={keyword:"multipleOf",type:"number",schemaType:"number",$data:!0,error:MR,code(n){let{gen:e,data:t,schemaCode:i,it:r}=n,s=r.opts.multipleOfPrecision,o=e.let("res"),a=s?(0,Ra._)`Math.abs(Math.round(${o}) - ${o}) > 1e-${s}`:(0,Ra._)`${o} !== parseInt(${o})`;n.fail$data((0,Ra._)`(${i} === 0 || (${o} = ${t}/${i}, ${a}))`)}};vf.default=ER});var F0=ne(xf=>{"use strict";Object.defineProperty(xf,"__esModule",{value:!0});function O0(n){let e=n.length,t=0,i=0,r;for(;i<e;)t++,r=n.charCodeAt(i++),r>=55296&&r<=56319&&i<e&&(r=n.charCodeAt(i),(r&64512)===56320&&i++);return t}xf.default=O0;O0.code='require("ajv/dist/runtime/ucs2length").default'});var k0=ne(bf=>{"use strict";Object.defineProperty(bf,"__esModule",{value:!0});var ns=Ve(),wR=Ze(),TR=F0(),AR={message({keyword:n,schemaCode:e}){let t=n==="maxLength"?"more":"fewer";return(0,ns.str)`must NOT have ${t} than ${e} characters`},params:({schemaCode:n})=>(0,ns._)`{limit: ${n}}`},RR={keyword:["maxLength","minLength"],type:"string",schemaType:"number",$data:!0,error:AR,code(n){let{keyword:e,data:t,schemaCode:i,it:r}=n,s=e==="maxLength"?ns.operators.GT:ns.operators.LT,o=r.opts.unicode===!1?(0,ns._)`${t}.length`:(0,ns._)`${(0,wR.useFunc)(n.gen,TR.default)}(${t})`;n.fail$data((0,ns._)`${o} ${s} ${i}`)}};bf.default=RR});var B0=ne(Sf=>{"use strict";Object.defineProperty(Sf,"__esModule",{value:!0});var CR=Gn(),PR=Ze(),no=Ve(),IR={message:({schemaCode:n})=>(0,no.str)`must match pattern "${n}"`,params:({schemaCode:n})=>(0,no._)`{pattern: ${n}}`},DR={keyword:"pattern",type:"string",schemaType:"string",$data:!0,error:IR,code(n){let{gen:e,data:t,$data:i,schema:r,schemaCode:s,it:o}=n,a=o.opts.unicodeRegExp?"u":"";if(i){let{regExp:c}=o.opts.code,l=c.code==="new RegExp"?(0,no._)`new RegExp`:(0,PR.useFunc)(e,c),u=e.let("valid");e.try(()=>e.assign(u,(0,no._)`${l}(${s}, ${a}).test(${t})`),()=>e.assign(u,!1)),n.fail$data((0,no._)`!${u}`)}else{let c=(0,CR.usePattern)(n,r);n.fail$data((0,no._)`!${c}.test(${t})`)}}};Sf.default=DR});var z0=ne(Mf=>{"use strict";Object.defineProperty(Mf,"__esModule",{value:!0});var Ca=Ve(),NR={message({keyword:n,schemaCode:e}){let t=n==="maxProperties"?"more":"fewer";return(0,Ca.str)`must NOT have ${t} than ${e} properties`},params:({schemaCode:n})=>(0,Ca._)`{limit: ${n}}`},LR={keyword:["maxProperties","minProperties"],type:"object",schemaType:"number",$data:!0,error:NR,code(n){let{keyword:e,data:t,schemaCode:i}=n,r=e==="maxProperties"?Ca.operators.GT:Ca.operators.LT;n.fail$data((0,Ca._)`Object.keys(${t}).length ${r} ${i}`)}};Mf.default=LR});var V0=ne(Ef=>{"use strict";Object.defineProperty(Ef,"__esModule",{value:!0});var Pa=Gn(),Ia=Ve(),UR=Ze(),OR={message:({params:{missingProperty:n}})=>(0,Ia.str)`must have required property '${n}'`,params:({params:{missingProperty:n}})=>(0,Ia._)`{missingProperty: ${n}}`},FR={keyword:"required",type:"object",schemaType:"array",$data:!0,error:OR,code(n){let{gen:e,schema:t,schemaCode:i,data:r,$data:s,it:o}=n,{opts:a}=o;if(!s&&t.length===0)return;let c=t.length>=a.loopRequired;if(o.allErrors?l():u(),a.strictRequired){let p=n.parentSchema.properties,{definedProperties:_}=n.it;for(let g of t)if(p?.[g]===void 0&&!_.has(g)){let m=o.schemaEnv.baseId+o.errSchemaPath,h=`required property "${g}" is not defined at "${m}" (strictRequired)`;(0,UR.checkStrictMode)(o,h,o.opts.strictRequired)}}function l(){if(c||s)n.block$data(Ia.nil,d);else for(let p of t)(0,Pa.checkReportMissingProp)(n,p)}function u(){let p=e.let("missing");if(c||s){let _=e.let("valid",!0);n.block$data(_,()=>f(p,_)),n.ok(_)}else e.if((0,Pa.checkMissingProp)(n,t,p)),(0,Pa.reportMissingProp)(n,p),e.else()}function d(){e.forOf("prop",i,p=>{n.setParams({missingProperty:p}),e.if((0,Pa.noPropertyInData)(e,r,p,a.ownProperties),()=>n.error())})}function f(p,_){n.setParams({missingProperty:p}),e.forOf(p,i,()=>{e.assign(_,(0,Pa.propertyInData)(e,r,p,a.ownProperties)),e.if((0,Ia.not)(_),()=>{n.error(),e.break()})},Ia.nil)}}};Ef.default=FR});var $0=ne(wf=>{"use strict";Object.defineProperty(wf,"__esModule",{value:!0});var Da=Ve(),kR={message({keyword:n,schemaCode:e}){let t=n==="maxItems"?"more":"fewer";return(0,Da.str)`must NOT have ${t} than ${e} items`},params:({schemaCode:n})=>(0,Da._)`{limit: ${n}}`},BR={keyword:["maxItems","minItems"],type:"array",schemaType:"number",$data:!0,error:kR,code(n){let{keyword:e,data:t,schemaCode:i}=n,r=e==="maxItems"?Da.operators.GT:Da.operators.LT;n.fail$data((0,Da._)`${t}.length ${r} ${i}`)}};wf.default=BR});var wu=ne(Tf=>{"use strict";Object.defineProperty(Tf,"__esModule",{value:!0});var H0=Hd();H0.code='require("ajv/dist/runtime/equal").default';Tf.default=H0});var G0=ne(Rf=>{"use strict";Object.defineProperty(Rf,"__esModule",{value:!0});var Af=ga(),jt=Ve(),zR=Ze(),VR=wu(),$R={message:({params:{i:n,j:e}})=>(0,jt.str)`must NOT have duplicate items (items ## ${e} and ${n} are identical)`,params:({params:{i:n,j:e}})=>(0,jt._)`{i: ${n}, j: ${e}}`},HR={keyword:"uniqueItems",type:"array",schemaType:"boolean",$data:!0,error:$R,code(n){let{gen:e,data:t,$data:i,schema:r,parentSchema:s,schemaCode:o,it:a}=n;if(!i&&!r)return;let c=e.let("valid"),l=s.items?(0,Af.getSchemaTypes)(s.items):[];n.block$data(c,u,(0,jt._)`${o} === false`),n.ok(c);function u(){let _=e.let("i",(0,jt._)`${t}.length`),g=e.let("j");n.setParams({i:_,j:g}),e.assign(c,!0),e.if((0,jt._)`${_} > 1`,()=>(d()?f:p)(_,g))}function d(){return l.length>0&&!l.some(_=>_==="object"||_==="array")}function f(_,g){let m=e.name("item"),h=(0,Af.checkDataTypes)(l,m,a.opts.strictNumbers,Af.DataType.Wrong),y=e.const("indices",(0,jt._)`{}`);e.for((0,jt._)`;${_}--;`,()=>{e.let(m,(0,jt._)`${t}[${_}]`),e.if(h,(0,jt._)`continue`),l.length>1&&e.if((0,jt._)`typeof ${m} == "string"`,(0,jt._)`${m} += "_"`),e.if((0,jt._)`typeof ${y}[${m}] == "number"`,()=>{e.assign(g,(0,jt._)`${y}[${m}]`),n.error(),e.assign(c,!1).break()}).code((0,jt._)`${y}[${m}] = ${_}`)})}function p(_,g){let m=(0,zR.useFunc)(e,VR.default),h=e.name("outer");e.label(h).for((0,jt._)`;${_}--;`,()=>e.for((0,jt._)`${g} = ${_}; ${g}--;`,()=>e.if((0,jt._)`${m}(${t}[${_}], ${t}[${g}])`,()=>{n.error(),e.assign(c,!1).break(h)})))}}};Rf.default=HR});var W0=ne(Pf=>{"use strict";Object.defineProperty(Pf,"__esModule",{value:!0});var Cf=Ve(),GR=Ze(),WR=wu(),qR={message:"must be equal to constant",params:({schemaCode:n})=>(0,Cf._)`{allowedValue: ${n}}`},XR={keyword:"const",$data:!0,error:qR,code(n){let{gen:e,data:t,$data:i,schemaCode:r,schema:s}=n;i||s&&typeof s=="object"?n.fail$data((0,Cf._)`!${(0,GR.useFunc)(e,WR.default)}(${t}, ${r})`):n.fail((0,Cf._)`${s} !== ${t}`)}};Pf.default=XR});var q0=ne(If=>{"use strict";Object.defineProperty(If,"__esModule",{value:!0});var Na=Ve(),jR=Ze(),YR=wu(),ZR={message:"must be equal to one of the allowed values",params:({schemaCode:n})=>(0,Na._)`{allowedValues: ${n}}`},KR={keyword:"enum",schemaType:"array",$data:!0,error:ZR,code(n){let{gen:e,data:t,$data:i,schema:r,schemaCode:s,it:o}=n;if(!i&&r.length===0)throw new Error("enum must have non-empty array");let a=r.length>=o.opts.loopEnum,c,l=()=>c??(c=(0,jR.useFunc)(e,YR.default)),u;if(a||i)u=e.let("valid"),n.block$data(u,d);else{if(!Array.isArray(r))throw new Error("ajv implementation error");let p=e.const("vSchema",s);u=(0,Na.or)(...r.map((_,g)=>f(p,g)))}n.pass(u);function d(){e.assign(u,!1),e.forOf("v",s,p=>e.if((0,Na._)`${l()}(${t}, ${p})`,()=>e.assign(u,!0).break()))}function f(p,_){let g=r[_];return typeof g=="object"&&g!==null?(0,Na._)`${l()}(${t}, ${p}[${_}])`:(0,Na._)`${t} === ${g}`}}};If.default=KR});var X0=ne(Df=>{"use strict";Object.defineProperty(Df,"__esModule",{value:!0});var JR=L0(),QR=U0(),eC=k0(),tC=B0(),nC=z0(),iC=V0(),rC=$0(),sC=G0(),oC=W0(),aC=q0(),cC=[JR.default,QR.default,eC.default,tC.default,nC.default,iC.default,rC.default,sC.default,{keyword:"type",schemaType:["string","array"]},{keyword:"nullable",schemaType:"boolean"},oC.default,aC.default];Df.default=cC});var Lf=ne(La=>{"use strict";Object.defineProperty(La,"__esModule",{value:!0});La.validateAdditionalItems=void 0;var is=Ve(),Nf=Ze(),lC={message:({params:{len:n}})=>(0,is.str)`must NOT have more than ${n} items`,params:({params:{len:n}})=>(0,is._)`{limit: ${n}}`},uC={keyword:"additionalItems",type:"array",schemaType:["boolean","object"],before:"uniqueItems",error:lC,code(n){let{parentSchema:e,it:t}=n,{items:i}=e;if(!Array.isArray(i)){(0,Nf.checkStrictMode)(t,'"additionalItems" is ignored when "items" is not an array of schemas');return}j0(n,i)}};function j0(n,e){let{gen:t,schema:i,data:r,keyword:s,it:o}=n;o.items=!0;let a=t.const("len",(0,is._)`${r}.length`);if(i===!1)n.setParams({len:e.length}),n.pass((0,is._)`${a} <= ${e.length}`);else if(typeof i=="object"&&!(0,Nf.alwaysValidSchema)(o,i)){let l=t.var("valid",(0,is._)`${a} <= ${e.length}`);t.if((0,is.not)(l),()=>c(l)),n.ok(l)}function c(l){t.forRange("i",e.length,a,u=>{n.subschema({keyword:s,dataProp:u,dataPropType:Nf.Type.Num},l),o.allErrors||t.if((0,is.not)(l),()=>t.break())})}}La.validateAdditionalItems=j0;La.default=uC});var Uf=ne(Ua=>{"use strict";Object.defineProperty(Ua,"__esModule",{value:!0});Ua.validateTuple=void 0;var Y0=Ve(),Tu=Ze(),hC=Gn(),dC={keyword:"items",type:"array",schemaType:["object","array","boolean"],before:"uniqueItems",code(n){let{schema:e,it:t}=n;if(Array.isArray(e))return Z0(n,"additionalItems",e);t.items=!0,!(0,Tu.alwaysValidSchema)(t,e)&&n.ok((0,hC.validateArray)(n))}};function Z0(n,e,t=n.schema){let{gen:i,parentSchema:r,data:s,keyword:o,it:a}=n;u(r),a.opts.unevaluated&&t.length&&a.items!==!0&&(a.items=Tu.mergeEvaluated.items(i,t.length,a.items));let c=i.name("valid"),l=i.const("len",(0,Y0._)`${s}.length`);t.forEach((d,f)=>{(0,Tu.alwaysValidSchema)(a,d)||(i.if((0,Y0._)`${l} > ${f}`,()=>n.subschema({keyword:o,schemaProp:f,dataProp:f},c)),n.ok(c))});function u(d){let{opts:f,errSchemaPath:p}=a,_=t.length,g=_===d.minItems&&(_===d.maxItems||d[e]===!1);if(f.strictTuples&&!g){let m=`"${o}" is ${_}-tuple, but minItems or maxItems/${e} are not specified or different at path "${p}"`;(0,Tu.checkStrictMode)(a,m,f.strictTuples)}}}Ua.validateTuple=Z0;Ua.default=dC});var K0=ne(Of=>{"use strict";Object.defineProperty(Of,"__esModule",{value:!0});var fC=Uf(),pC={keyword:"prefixItems",type:"array",schemaType:["array"],before:"uniqueItems",code:n=>(0,fC.validateTuple)(n,"items")};Of.default=pC});var Q0=ne(Ff=>{"use strict";Object.defineProperty(Ff,"__esModule",{value:!0});var J0=Ve(),mC=Ze(),gC=Gn(),_C=Lf(),yC={message:({params:{len:n}})=>(0,J0.str)`must NOT have more than ${n} items`,params:({params:{len:n}})=>(0,J0._)`{limit: ${n}}`},vC={keyword:"items",type:"array",schemaType:["object","boolean"],before:"uniqueItems",error:yC,code(n){let{schema:e,parentSchema:t,it:i}=n,{prefixItems:r}=t;i.items=!0,!(0,mC.alwaysValidSchema)(i,e)&&(r?(0,_C.validateAdditionalItems)(n,r):n.ok((0,gC.validateArray)(n)))}};Ff.default=vC});var ey=ne(kf=>{"use strict";Object.defineProperty(kf,"__esModule",{value:!0});var qn=Ve(),Au=Ze(),xC={message:({params:{min:n,max:e}})=>e===void 0?(0,qn.str)`must contain at least ${n} valid item(s)`:(0,qn.str)`must contain at least ${n} and no more than ${e} valid item(s)`,params:({params:{min:n,max:e}})=>e===void 0?(0,qn._)`{minContains: ${n}}`:(0,qn._)`{minContains: ${n}, maxContains: ${e}}`},bC={keyword:"contains",type:"array",schemaType:["object","boolean"],before:"uniqueItems",trackErrors:!0,error:xC,code(n){let{gen:e,schema:t,parentSchema:i,data:r,it:s}=n,o,a,{minContains:c,maxContains:l}=i;s.opts.next?(o=c===void 0?1:c,a=l):o=1;let u=e.const("len",(0,qn._)`${r}.length`);if(n.setParams({min:o,max:a}),a===void 0&&o===0){(0,Au.checkStrictMode)(s,'"minContains" == 0 without "maxContains": "contains" keyword ignored');return}if(a!==void 0&&o>a){(0,Au.checkStrictMode)(s,'"minContains" > "maxContains" is always invalid'),n.fail();return}if((0,Au.alwaysValidSchema)(s,t)){let g=(0,qn._)`${u} >= ${o}`;a!==void 0&&(g=(0,qn._)`${g} && ${u} <= ${a}`),n.pass(g);return}s.items=!0;let d=e.name("valid");a===void 0&&o===1?p(d,()=>e.if(d,()=>e.break())):o===0?(e.let(d,!0),a!==void 0&&e.if((0,qn._)`${r}.length > 0`,f)):(e.let(d,!1),f()),n.result(d,()=>n.reset());function f(){let g=e.name("_valid"),m=e.let("count",0);p(g,()=>e.if(g,()=>_(m)))}function p(g,m){e.forRange("i",0,u,h=>{n.subschema({keyword:"contains",dataProp:h,dataPropType:Au.Type.Num,compositeRule:!0},g),m()})}function _(g){e.code((0,qn._)`${g}++`),a===void 0?e.if((0,qn._)`${g} >= ${o}`,()=>e.assign(d,!0).break()):(e.if((0,qn._)`${g} > ${a}`,()=>e.assign(d,!1).break()),o===1?e.assign(d,!0):e.if((0,qn._)`${g} >= ${o}`,()=>e.assign(d,!0)))}}};kf.default=bC});var Ru=ne(xi=>{"use strict";Object.defineProperty(xi,"__esModule",{value:!0});xi.validateSchemaDeps=xi.validatePropertyDeps=xi.error=void 0;var Bf=Ve(),SC=Ze(),Oa=Gn();xi.error={message:({params:{property:n,depsCount:e,deps:t}})=>{let i=e===1?"property":"properties";return(0,Bf.str)`must have ${i} ${t} when property ${n} is present`},params:({params:{property:n,depsCount:e,deps:t,missingProperty:i}})=>(0,Bf._)`{property: ${n},
    missingProperty: ${i},
    depsCount: ${e},
    deps: ${t}}`};var MC={keyword:"dependencies",type:"object",schemaType:"object",error:xi.error,code(n){let[e,t]=EC(n);ty(n,e),ny(n,t)}};function EC({schema:n}){let e={},t={};for(let i in n){if(i==="__proto__")continue;let r=Array.isArray(n[i])?e:t;r[i]=n[i]}return[e,t]}function ty(n,e=n.schema){let{gen:t,data:i,it:r}=n;if(Object.keys(e).length===0)return;let s=t.let("missing");for(let o in e){let a=e[o];if(a.length===0)continue;let c=(0,Oa.propertyInData)(t,i,o,r.opts.ownProperties);n.setParams({property:o,depsCount:a.length,deps:a.join(", ")}),r.allErrors?t.if(c,()=>{for(let l of a)(0,Oa.checkReportMissingProp)(n,l)}):(t.if((0,Bf._)`${c} && (${(0,Oa.checkMissingProp)(n,a,s)})`),(0,Oa.reportMissingProp)(n,s),t.else())}}xi.validatePropertyDeps=ty;function ny(n,e=n.schema){let{gen:t,data:i,keyword:r,it:s}=n,o=t.name("valid");for(let a in e)(0,SC.alwaysValidSchema)(s,e[a])||(t.if((0,Oa.propertyInData)(t,i,a,s.opts.ownProperties),()=>{let c=n.subschema({keyword:r,schemaProp:a},o);n.mergeValidEvaluated(c,o)},()=>t.var(o,!0)),n.ok(o))}xi.validateSchemaDeps=ny;xi.default=MC});var ry=ne(zf=>{"use strict";Object.defineProperty(zf,"__esModule",{value:!0});var iy=Ve(),wC=Ze(),TC={message:"property name must be valid",params:({params:n})=>(0,iy._)`{propertyName: ${n.propertyName}}`},AC={keyword:"propertyNames",type:"object",schemaType:["object","boolean"],error:TC,code(n){let{gen:e,schema:t,data:i,it:r}=n;if((0,wC.alwaysValidSchema)(r,t))return;let s=e.name("valid");e.forIn("key",i,o=>{n.setParams({propertyName:o}),n.subschema({keyword:"propertyNames",data:o,dataTypes:["string"],propertyName:o,compositeRule:!0},s),e.if((0,iy.not)(s),()=>{n.error(!0),r.allErrors||e.break()})}),n.ok(s)}};zf.default=AC});var $f=ne(Vf=>{"use strict";Object.defineProperty(Vf,"__esModule",{value:!0});var Cu=Gn(),si=Ve(),RC=Hn(),Pu=Ze(),CC={message:"must NOT have additional properties",params:({params:n})=>(0,si._)`{additionalProperty: ${n.additionalProperty}}`},PC={keyword:"additionalProperties",type:["object"],schemaType:["boolean","object"],allowUndefined:!0,trackErrors:!0,error:CC,code(n){let{gen:e,schema:t,parentSchema:i,data:r,errsCount:s,it:o}=n;if(!s)throw new Error("ajv implementation error");let{allErrors:a,opts:c}=o;if(o.props=!0,c.removeAdditional!=="all"&&(0,Pu.alwaysValidSchema)(o,t))return;let l=(0,Cu.allSchemaProperties)(i.properties),u=(0,Cu.allSchemaProperties)(i.patternProperties);d(),n.ok((0,si._)`${s} === ${RC.default.errors}`);function d(){e.forIn("key",r,m=>{!l.length&&!u.length?_(m):e.if(f(m),()=>_(m))})}function f(m){let h;if(l.length>8){let y=(0,Pu.schemaRefOrVal)(o,i.properties,"properties");h=(0,Cu.isOwnProperty)(e,y,m)}else l.length?h=(0,si.or)(...l.map(y=>(0,si._)`${m} === ${y}`)):h=si.nil;return u.length&&(h=(0,si.or)(h,...u.map(y=>(0,si._)`${(0,Cu.usePattern)(n,y)}.test(${m})`))),(0,si.not)(h)}function p(m){e.code((0,si._)`delete ${r}[${m}]`)}function _(m){if(c.removeAdditional==="all"||c.removeAdditional&&t===!1){p(m);return}if(t===!1){n.setParams({additionalProperty:m}),n.error(),a||e.break();return}if(typeof t=="object"&&!(0,Pu.alwaysValidSchema)(o,t)){let h=e.name("valid");c.removeAdditional==="failing"?(g(m,h,!1),e.if((0,si.not)(h),()=>{n.reset(),p(m)})):(g(m,h),a||e.if((0,si.not)(h),()=>e.break()))}}function g(m,h,y){let x={keyword:"additionalProperties",dataProp:m,dataPropType:Pu.Type.Str};y===!1&&Object.assign(x,{compositeRule:!0,createErrors:!1,allErrors:!1}),n.subschema(x,h)}}};Vf.default=PC});var ay=ne(Gf=>{"use strict";Object.defineProperty(Gf,"__esModule",{value:!0});var IC=xa(),sy=Gn(),Hf=Ze(),oy=$f(),DC={keyword:"properties",type:"object",schemaType:"object",code(n){let{gen:e,schema:t,parentSchema:i,data:r,it:s}=n;s.opts.removeAdditional==="all"&&i.additionalProperties===void 0&&oy.default.code(new IC.KeywordCxt(s,oy.default,"additionalProperties"));let o=(0,sy.allSchemaProperties)(t);for(let d of o)s.definedProperties.add(d);s.opts.unevaluated&&o.length&&s.props!==!0&&(s.props=Hf.mergeEvaluated.props(e,(0,Hf.toHash)(o),s.props));let a=o.filter(d=>!(0,Hf.alwaysValidSchema)(s,t[d]));if(a.length===0)return;let c=e.name("valid");for(let d of a)l(d)?u(d):(e.if((0,sy.propertyInData)(e,r,d,s.opts.ownProperties)),u(d),s.allErrors||e.else().var(c,!0),e.endIf()),n.it.definedProperties.add(d),n.ok(c);function l(d){return s.opts.useDefaults&&!s.compositeRule&&t[d].default!==void 0}function u(d){n.subschema({keyword:"properties",schemaProp:d,dataProp:d},c)}}};Gf.default=DC});var hy=ne(Wf=>{"use strict";Object.defineProperty(Wf,"__esModule",{value:!0});var cy=Gn(),Iu=Ve(),ly=Ze(),uy=Ze(),NC={keyword:"patternProperties",type:"object",schemaType:"object",code(n){let{gen:e,schema:t,data:i,parentSchema:r,it:s}=n,{opts:o}=s,a=(0,cy.allSchemaProperties)(t),c=a.filter(g=>(0,ly.alwaysValidSchema)(s,t[g]));if(a.length===0||c.length===a.length&&(!s.opts.unevaluated||s.props===!0))return;let l=o.strictSchema&&!o.allowMatchingProperties&&r.properties,u=e.name("valid");s.props!==!0&&!(s.props instanceof Iu.Name)&&(s.props=(0,uy.evaluatedPropsToName)(e,s.props));let{props:d}=s;f();function f(){for(let g of a)l&&p(g),s.allErrors?_(g):(e.var(u,!0),_(g),e.if(u))}function p(g){for(let m in l)new RegExp(g).test(m)&&(0,ly.checkStrictMode)(s,`property ${m} matches pattern ${g} (use allowMatchingProperties)`)}function _(g){e.forIn("key",i,m=>{e.if((0,Iu._)`${(0,cy.usePattern)(n,g)}.test(${m})`,()=>{let h=c.includes(g);h||n.subschema({keyword:"patternProperties",schemaProp:g,dataProp:m,dataPropType:uy.Type.Str},u),s.opts.unevaluated&&d!==!0?e.assign((0,Iu._)`${d}[${m}]`,!0):!h&&!s.allErrors&&e.if((0,Iu.not)(u),()=>e.break())})})}}};Wf.default=NC});var dy=ne(qf=>{"use strict";Object.defineProperty(qf,"__esModule",{value:!0});var LC=Ze(),UC={keyword:"not",schemaType:["object","boolean"],trackErrors:!0,code(n){let{gen:e,schema:t,it:i}=n;if((0,LC.alwaysValidSchema)(i,t)){n.fail();return}let r=e.name("valid");n.subschema({keyword:"not",compositeRule:!0,createErrors:!1,allErrors:!1},r),n.failResult(r,()=>n.reset(),()=>n.error())},error:{message:"must NOT be valid"}};qf.default=UC});var fy=ne(Xf=>{"use strict";Object.defineProperty(Xf,"__esModule",{value:!0});var OC=Gn(),FC={keyword:"anyOf",schemaType:"array",trackErrors:!0,code:OC.validateUnion,error:{message:"must match a schema in anyOf"}};Xf.default=FC});var py=ne(jf=>{"use strict";Object.defineProperty(jf,"__esModule",{value:!0});var Du=Ve(),kC=Ze(),BC={message:"must match exactly one schema in oneOf",params:({params:n})=>(0,Du._)`{passingSchemas: ${n.passing}}`},zC={keyword:"oneOf",schemaType:"array",trackErrors:!0,error:BC,code(n){let{gen:e,schema:t,parentSchema:i,it:r}=n;if(!Array.isArray(t))throw new Error("ajv implementation error");if(r.opts.discriminator&&i.discriminator)return;let s=t,o=e.let("valid",!1),a=e.let("passing",null),c=e.name("_valid");n.setParams({passing:a}),e.block(l),n.result(o,()=>n.reset(),()=>n.error(!0));function l(){s.forEach((u,d)=>{let f;(0,kC.alwaysValidSchema)(r,u)?e.var(c,!0):f=n.subschema({keyword:"oneOf",schemaProp:d,compositeRule:!0},c),d>0&&e.if((0,Du._)`${c} && ${o}`).assign(o,!1).assign(a,(0,Du._)`[${a}, ${d}]`).else(),e.if(c,()=>{e.assign(o,!0),e.assign(a,d),f&&n.mergeEvaluated(f,Du.Name)})})}}};jf.default=zC});var my=ne(Yf=>{"use strict";Object.defineProperty(Yf,"__esModule",{value:!0});var VC=Ze(),$C={keyword:"allOf",schemaType:"array",code(n){let{gen:e,schema:t,it:i}=n;if(!Array.isArray(t))throw new Error("ajv implementation error");let r=e.name("valid");t.forEach((s,o)=>{if((0,VC.alwaysValidSchema)(i,s))return;let a=n.subschema({keyword:"allOf",schemaProp:o},r);n.ok(r),n.mergeEvaluated(a)})}};Yf.default=$C});var yy=ne(Zf=>{"use strict";Object.defineProperty(Zf,"__esModule",{value:!0});var Nu=Ve(),_y=Ze(),HC={message:({params:n})=>(0,Nu.str)`must match "${n.ifClause}" schema`,params:({params:n})=>(0,Nu._)`{failingKeyword: ${n.ifClause}}`},GC={keyword:"if",schemaType:["object","boolean"],trackErrors:!0,error:HC,code(n){let{gen:e,parentSchema:t,it:i}=n;t.then===void 0&&t.else===void 0&&(0,_y.checkStrictMode)(i,'"if" without "then" and "else" is ignored');let r=gy(i,"then"),s=gy(i,"else");if(!r&&!s)return;let o=e.let("valid",!0),a=e.name("_valid");if(c(),n.reset(),r&&s){let u=e.let("ifClause");n.setParams({ifClause:u}),e.if(a,l("then",u),l("else",u))}else r?e.if(a,l("then")):e.if((0,Nu.not)(a),l("else"));n.pass(o,()=>n.error(!0));function c(){let u=n.subschema({keyword:"if",compositeRule:!0,createErrors:!1,allErrors:!1},a);n.mergeEvaluated(u)}function l(u,d){return()=>{let f=n.subschema({keyword:u},a);e.assign(o,a),n.mergeValidEvaluated(f,o),d?e.assign(d,(0,Nu._)`${u}`):n.setParams({ifClause:u})}}}};function gy(n,e){let t=n.schema[e];return t!==void 0&&!(0,_y.alwaysValidSchema)(n,t)}Zf.default=GC});var vy=ne(Kf=>{"use strict";Object.defineProperty(Kf,"__esModule",{value:!0});var WC=Ze(),qC={keyword:["then","else"],schemaType:["object","boolean"],code({keyword:n,parentSchema:e,it:t}){e.if===void 0&&(0,WC.checkStrictMode)(t,`"${n}" without "if" is ignored`)}};Kf.default=qC});var xy=ne(Jf=>{"use strict";Object.defineProperty(Jf,"__esModule",{value:!0});var XC=Lf(),jC=K0(),YC=Uf(),ZC=Q0(),KC=ey(),JC=Ru(),QC=ry(),eP=$f(),tP=ay(),nP=hy(),iP=dy(),rP=fy(),sP=py(),oP=my(),aP=yy(),cP=vy();function lP(n=!1){let e=[iP.default,rP.default,sP.default,oP.default,aP.default,cP.default,QC.default,eP.default,JC.default,tP.default,nP.default];return n?e.push(jC.default,ZC.default):e.push(XC.default,YC.default),e.push(KC.default),e}Jf.default=lP});var ep=ne(Fa=>{"use strict";Object.defineProperty(Fa,"__esModule",{value:!0});Fa.dynamicAnchor=void 0;var Qf=Ve(),uP=Hn(),by=Sa(),hP=Su(),dP={keyword:"$dynamicAnchor",schemaType:"string",code:n=>Sy(n,n.schema)};function Sy(n,e){let{gen:t,it:i}=n;i.schemaEnv.root.dynamicAnchors[e]=!0;let r=(0,Qf._)`${uP.default.dynamicAnchors}${(0,Qf.getProperty)(e)}`,s=i.errSchemaPath==="#"?i.validateName:fP(n);t.if((0,Qf._)`!${r}`,()=>t.assign(r,s))}Fa.dynamicAnchor=Sy;function fP(n){let{schemaEnv:e,schema:t,self:i}=n.it,{root:r,baseId:s,localRefs:o,meta:a}=e.root,{schemaId:c}=i.opts,l=new by.SchemaEnv({schema:t,schemaId:c,root:r,baseId:s,localRefs:o,meta:a});return by.compileSchema.call(i,l),(0,hP.getValidate)(n,l)}Fa.default=dP});var tp=ne(ka=>{"use strict";Object.defineProperty(ka,"__esModule",{value:!0});ka.dynamicRef=void 0;var My=Ve(),pP=Hn(),Ey=Su(),mP={keyword:"$dynamicRef",schemaType:"string",code:n=>wy(n,n.schema)};function wy(n,e){let{gen:t,keyword:i,it:r}=n;if(e[0]!=="#")throw new Error(`"${i}" only supports hash fragment reference`);let s=e.slice(1);if(r.allErrors)o();else{let c=t.let("valid",!1);o(c),n.ok(c)}function o(c){if(r.schemaEnv.root.dynamicAnchors[s]){let l=t.let("_v",(0,My._)`${pP.default.dynamicAnchors}${(0,My.getProperty)(s)}`);t.if(l,a(l,c),a(r.validateName,c))}else a(r.validateName,c)()}function a(c,l){return l?()=>t.block(()=>{(0,Ey.callRef)(n,c),t.let(l,!0)}):()=>(0,Ey.callRef)(n,c)}}ka.dynamicRef=wy;ka.default=mP});var Ty=ne(np=>{"use strict";Object.defineProperty(np,"__esModule",{value:!0});var gP=ep(),_P=Ze(),yP={keyword:"$recursiveAnchor",schemaType:"boolean",code(n){n.schema?(0,gP.dynamicAnchor)(n,""):(0,_P.checkStrictMode)(n.it,"$recursiveAnchor: false is ignored")}};np.default=yP});var Ay=ne(ip=>{"use strict";Object.defineProperty(ip,"__esModule",{value:!0});var vP=tp(),xP={keyword:"$recursiveRef",schemaType:"string",code:n=>(0,vP.dynamicRef)(n,n.schema)};ip.default=xP});var Ry=ne(rp=>{"use strict";Object.defineProperty(rp,"__esModule",{value:!0});var bP=ep(),SP=tp(),MP=Ty(),EP=Ay(),wP=[bP.default,SP.default,MP.default,EP.default];rp.default=wP});var Py=ne(sp=>{"use strict";Object.defineProperty(sp,"__esModule",{value:!0});var Cy=Ru(),TP={keyword:"dependentRequired",type:"object",schemaType:"object",error:Cy.error,code:n=>(0,Cy.validatePropertyDeps)(n)};sp.default=TP});var Iy=ne(op=>{"use strict";Object.defineProperty(op,"__esModule",{value:!0});var AP=Ru(),RP={keyword:"dependentSchemas",type:"object",schemaType:"object",code:n=>(0,AP.validateSchemaDeps)(n)};op.default=RP});var Dy=ne(ap=>{"use strict";Object.defineProperty(ap,"__esModule",{value:!0});var CP=Ze(),PP={keyword:["maxContains","minContains"],type:"array",schemaType:"number",code({keyword:n,parentSchema:e,it:t}){e.contains===void 0&&(0,CP.checkStrictMode)(t,`"${n}" without "contains" is ignored`)}};ap.default=PP});var Ny=ne(cp=>{"use strict";Object.defineProperty(cp,"__esModule",{value:!0});var IP=Py(),DP=Iy(),NP=Dy(),LP=[IP.default,DP.default,NP.default];cp.default=LP});var Uy=ne(lp=>{"use strict";Object.defineProperty(lp,"__esModule",{value:!0});var _r=Ve(),Ly=Ze(),UP=Hn(),OP={message:"must NOT have unevaluated properties",params:({params:n})=>(0,_r._)`{unevaluatedProperty: ${n.unevaluatedProperty}}`},FP={keyword:"unevaluatedProperties",type:"object",schemaType:["boolean","object"],trackErrors:!0,error:OP,code(n){let{gen:e,schema:t,data:i,errsCount:r,it:s}=n;if(!r)throw new Error("ajv implementation error");let{allErrors:o,props:a}=s;a instanceof _r.Name?e.if((0,_r._)`${a} !== true`,()=>e.forIn("key",i,d=>e.if(l(a,d),()=>c(d)))):a!==!0&&e.forIn("key",i,d=>a===void 0?c(d):e.if(u(a,d),()=>c(d))),s.props=!0,n.ok((0,_r._)`${r} === ${UP.default.errors}`);function c(d){if(t===!1){n.setParams({unevaluatedProperty:d}),n.error(),o||e.break();return}if(!(0,Ly.alwaysValidSchema)(s,t)){let f=e.name("valid");n.subschema({keyword:"unevaluatedProperties",dataProp:d,dataPropType:Ly.Type.Str},f),o||e.if((0,_r.not)(f),()=>e.break())}}function l(d,f){return(0,_r._)`!${d} || !${d}[${f}]`}function u(d,f){let p=[];for(let _ in d)d[_]===!0&&p.push((0,_r._)`${f} !== ${_}`);return(0,_r.and)(...p)}}};lp.default=FP});var Fy=ne(up=>{"use strict";Object.defineProperty(up,"__esModule",{value:!0});var rs=Ve(),Oy=Ze(),kP={message:({params:{len:n}})=>(0,rs.str)`must NOT have more than ${n} items`,params:({params:{len:n}})=>(0,rs._)`{limit: ${n}}`},BP={keyword:"unevaluatedItems",type:"array",schemaType:["boolean","object"],error:kP,code(n){let{gen:e,schema:t,data:i,it:r}=n,s=r.items||0;if(s===!0)return;let o=e.const("len",(0,rs._)`${i}.length`);if(t===!1)n.setParams({len:s}),n.fail((0,rs._)`${o} > ${s}`);else if(typeof t=="object"&&!(0,Oy.alwaysValidSchema)(r,t)){let c=e.var("valid",(0,rs._)`${o} <= ${s}`);e.if((0,rs.not)(c),()=>a(c,s)),n.ok(c)}r.items=!0;function a(c,l){e.forRange("i",l,o,u=>{n.subschema({keyword:"unevaluatedItems",dataProp:u,dataPropType:Oy.Type.Num},c),r.allErrors||e.if((0,rs.not)(c),()=>e.break())})}}};up.default=BP});var ky=ne(hp=>{"use strict";Object.defineProperty(hp,"__esModule",{value:!0});var zP=Uy(),VP=Fy(),$P=[zP.default,VP.default];hp.default=$P});var By=ne(dp=>{"use strict";Object.defineProperty(dp,"__esModule",{value:!0});var Lt=Ve(),HP={message:({schemaCode:n})=>(0,Lt.str)`must match format "${n}"`,params:({schemaCode:n})=>(0,Lt._)`{format: ${n}}`},GP={keyword:"format",type:["number","string"],schemaType:"string",$data:!0,error:HP,code(n,e){let{gen:t,data:i,$data:r,schema:s,schemaCode:o,it:a}=n,{opts:c,errSchemaPath:l,schemaEnv:u,self:d}=a;if(!c.validateFormats)return;r?f():p();function f(){let _=t.scopeValue("formats",{ref:d.formats,code:c.code.formats}),g=t.const("fDef",(0,Lt._)`${_}[${o}]`),m=t.let("fType"),h=t.let("format");t.if((0,Lt._)`typeof ${g} == "object" && !(${g} instanceof RegExp)`,()=>t.assign(m,(0,Lt._)`${g}.type || "string"`).assign(h,(0,Lt._)`${g}.validate`),()=>t.assign(m,(0,Lt._)`"string"`).assign(h,g)),n.fail$data((0,Lt.or)(y(),x()));function y(){return c.strictSchema===!1?Lt.nil:(0,Lt._)`${o} && !${h}`}function x(){let v=u.$async?(0,Lt._)`(${g}.async ? await ${h}(${i}) : ${h}(${i}))`:(0,Lt._)`${h}(${i})`,w=(0,Lt._)`(typeof ${h} == "function" ? ${v} : ${h}.test(${i}))`;return(0,Lt._)`${h} && ${h} !== true && ${m} === ${e} && !${w}`}}function p(){let _=d.formats[s];if(!_){y();return}if(_===!0)return;let[g,m,h]=x(_);g===e&&n.pass(v());function y(){if(c.strictSchema===!1){d.logger.warn(w());return}throw new Error(w());function w(){return`unknown format "${s}" ignored in schema at path "${l}"`}}function x(w){let A=w instanceof RegExp?(0,Lt.regexpCode)(w):c.code.formats?(0,Lt._)`${c.code.formats}${(0,Lt.getProperty)(s)}`:void 0,C=t.scopeValue("formats",{key:s,ref:w,code:A});return typeof w=="object"&&!(w instanceof RegExp)?[w.type||"string",w.validate,(0,Lt._)`${C}.validate`]:["string",w,C]}function v(){if(typeof _=="object"&&!(_ instanceof RegExp)&&_.async){if(!u.$async)throw new Error("async format in sync schema");return(0,Lt._)`await ${h}(${i})`}return typeof m=="function"?(0,Lt._)`${h}(${i})`:(0,Lt._)`${h}.test(${i})`}}}};dp.default=GP});var zy=ne(fp=>{"use strict";Object.defineProperty(fp,"__esModule",{value:!0});var WP=By(),qP=[WP.default];fp.default=qP});var Vy=ne(io=>{"use strict";Object.defineProperty(io,"__esModule",{value:!0});io.contentVocabulary=io.metadataVocabulary=void 0;io.metadataVocabulary=["title","description","default","deprecated","readOnly","writeOnly","examples"];io.contentVocabulary=["contentMediaType","contentEncoding","contentSchema"]});var Hy=ne(pp=>{"use strict";Object.defineProperty(pp,"__esModule",{value:!0});var XP=N0(),jP=X0(),YP=xy(),ZP=Ry(),KP=Ny(),JP=ky(),QP=zy(),$y=Vy(),eI=[ZP.default,XP.default,jP.default,(0,YP.default)(!0),QP.default,$y.metadataVocabulary,$y.contentVocabulary,KP.default,JP.default];pp.default=eI});var Wy=ne(Lu=>{"use strict";Object.defineProperty(Lu,"__esModule",{value:!0});Lu.DiscrError=void 0;var Gy;(function(n){n.Tag="tag",n.Mapping="mapping"})(Gy||(Lu.DiscrError=Gy={}))});var Xy=ne(gp=>{"use strict";Object.defineProperty(gp,"__esModule",{value:!0});var ro=Ve(),mp=Wy(),qy=Sa(),tI=ba(),nI=Ze(),iI={message:({params:{discrError:n,tagName:e}})=>n===mp.DiscrError.Tag?`tag "${e}" must be string`:`value of tag "${e}" must be in oneOf`,params:({params:{discrError:n,tag:e,tagName:t}})=>(0,ro._)`{error: ${n}, tag: ${t}, tagValue: ${e}}`},rI={keyword:"discriminator",type:"object",schemaType:"object",error:iI,code(n){let{gen:e,data:t,schema:i,parentSchema:r,it:s}=n,{oneOf:o}=r;if(!s.opts.discriminator)throw new Error("discriminator: requires discriminator option");let a=i.propertyName;if(typeof a!="string")throw new Error("discriminator: requires propertyName");if(i.mapping)throw new Error("discriminator: mapping is not supported");if(!o)throw new Error("discriminator: requires oneOf keyword");let c=e.let("valid",!1),l=e.const("tag",(0,ro._)`${t}${(0,ro.getProperty)(a)}`);e.if((0,ro._)`typeof ${l} == "string"`,()=>u(),()=>n.error(!1,{discrError:mp.DiscrError.Tag,tag:l,tagName:a})),n.ok(c);function u(){let p=f();e.if(!1);for(let _ in p)e.elseIf((0,ro._)`${l} === ${_}`),e.assign(c,d(p[_]));e.else(),n.error(!1,{discrError:mp.DiscrError.Mapping,tag:l,tagName:a}),e.endIf()}function d(p){let _=e.name("valid"),g=n.subschema({keyword:"oneOf",schemaProp:p},_);return n.mergeEvaluated(g,ro.Name),_}function f(){var p;let _={},g=h(r),m=!0;for(let v=0;v<o.length;v++){let w=o[v];if(w?.$ref&&!(0,nI.schemaHasRulesButRef)(w,s.self.RULES)){let C=w.$ref;if(w=qy.resolveRef.call(s.self,s.schemaEnv.root,s.baseId,C),w instanceof qy.SchemaEnv&&(w=w.schema),w===void 0)throw new tI.default(s.opts.uriResolver,s.baseId,C)}let A=(p=w?.properties)===null||p===void 0?void 0:p[a];if(typeof A!="object")throw new Error(`discriminator: oneOf subschemas (or referenced schemas) must have "properties/${a}"`);m=m&&(g||h(w)),y(A,v)}if(!m)throw new Error(`discriminator: "${a}" must be required`);return _;function h({required:v}){return Array.isArray(v)&&v.includes(a)}function y(v,w){if(v.const)x(v.const,w);else if(v.enum)for(let A of v.enum)x(A,w);else throw new Error(`discriminator: "properties/${a}" must have "const" or "enum"`)}function x(v,w){if(typeof v!="string"||v in _)throw new Error(`discriminator: "${a}" values must be unique strings`);_[v]=w}}}};gp.default=rI});var jy=ne((YU,sI)=>{sI.exports={$schema:"https://json-schema.org/draft/2020-12/schema",$id:"https://json-schema.org/draft/2020-12/schema",$vocabulary:{"https://json-schema.org/draft/2020-12/vocab/core":!0,"https://json-schema.org/draft/2020-12/vocab/applicator":!0,"https://json-schema.org/draft/2020-12/vocab/unevaluated":!0,"https://json-schema.org/draft/2020-12/vocab/validation":!0,"https://json-schema.org/draft/2020-12/vocab/meta-data":!0,"https://json-schema.org/draft/2020-12/vocab/format-annotation":!0,"https://json-schema.org/draft/2020-12/vocab/content":!0},$dynamicAnchor:"meta",title:"Core and Validation specifications meta-schema",allOf:[{$ref:"meta/core"},{$ref:"meta/applicator"},{$ref:"meta/unevaluated"},{$ref:"meta/validation"},{$ref:"meta/meta-data"},{$ref:"meta/format-annotation"},{$ref:"meta/content"}],type:["object","boolean"],$comment:"This meta-schema also defines keywords that have appeared in previous drafts in order to prevent incompatible extensions as they remain in common use.",properties:{definitions:{$comment:'"definitions" has been replaced by "$defs".',type:"object",additionalProperties:{$dynamicRef:"#meta"},deprecated:!0,default:{}},dependencies:{$comment:'"dependencies" has been split and replaced by "dependentSchemas" and "dependentRequired" in order to serve their differing semantics.',type:"object",additionalProperties:{anyOf:[{$dynamicRef:"#meta"},{$ref:"meta/validation#/$defs/stringArray"}]},deprecated:!0,default:{}},$recursiveAnchor:{$comment:'"$recursiveAnchor" has been replaced by "$dynamicAnchor".',$ref:"meta/core#/$defs/anchorString",deprecated:!0},$recursiveRef:{$comment:'"$recursiveRef" has been replaced by "$dynamicRef".',$ref:"meta/core#/$defs/uriReferenceString",deprecated:!0}}}});var Yy=ne((ZU,oI)=>{oI.exports={$schema:"https://json-schema.org/draft/2020-12/schema",$id:"https://json-schema.org/draft/2020-12/meta/applicator",$vocabulary:{"https://json-schema.org/draft/2020-12/vocab/applicator":!0},$dynamicAnchor:"meta",title:"Applicator vocabulary meta-schema",type:["object","boolean"],properties:{prefixItems:{$ref:"#/$defs/schemaArray"},items:{$dynamicRef:"#meta"},contains:{$dynamicRef:"#meta"},additionalProperties:{$dynamicRef:"#meta"},properties:{type:"object",additionalProperties:{$dynamicRef:"#meta"},default:{}},patternProperties:{type:"object",additionalProperties:{$dynamicRef:"#meta"},propertyNames:{format:"regex"},default:{}},dependentSchemas:{type:"object",additionalProperties:{$dynamicRef:"#meta"},default:{}},propertyNames:{$dynamicRef:"#meta"},if:{$dynamicRef:"#meta"},then:{$dynamicRef:"#meta"},else:{$dynamicRef:"#meta"},allOf:{$ref:"#/$defs/schemaArray"},anyOf:{$ref:"#/$defs/schemaArray"},oneOf:{$ref:"#/$defs/schemaArray"},not:{$dynamicRef:"#meta"}},$defs:{schemaArray:{type:"array",minItems:1,items:{$dynamicRef:"#meta"}}}}});var Zy=ne((KU,aI)=>{aI.exports={$schema:"https://json-schema.org/draft/2020-12/schema",$id:"https://json-schema.org/draft/2020-12/meta/unevaluated",$vocabulary:{"https://json-schema.org/draft/2020-12/vocab/unevaluated":!0},$dynamicAnchor:"meta",title:"Unevaluated applicator vocabulary meta-schema",type:["object","boolean"],properties:{unevaluatedItems:{$dynamicRef:"#meta"},unevaluatedProperties:{$dynamicRef:"#meta"}}}});var Ky=ne((JU,cI)=>{cI.exports={$schema:"https://json-schema.org/draft/2020-12/schema",$id:"https://json-schema.org/draft/2020-12/meta/content",$vocabulary:{"https://json-schema.org/draft/2020-12/vocab/content":!0},$dynamicAnchor:"meta",title:"Content vocabulary meta-schema",type:["object","boolean"],properties:{contentEncoding:{type:"string"},contentMediaType:{type:"string"},contentSchema:{$dynamicRef:"#meta"}}}});var Jy=ne((QU,lI)=>{lI.exports={$schema:"https://json-schema.org/draft/2020-12/schema",$id:"https://json-schema.org/draft/2020-12/meta/core",$vocabulary:{"https://json-schema.org/draft/2020-12/vocab/core":!0},$dynamicAnchor:"meta",title:"Core vocabulary meta-schema",type:["object","boolean"],properties:{$id:{$ref:"#/$defs/uriReferenceString",$comment:"Non-empty fragments not allowed.",pattern:"^[^#]*#?$"},$schema:{$ref:"#/$defs/uriString"},$ref:{$ref:"#/$defs/uriReferenceString"},$anchor:{$ref:"#/$defs/anchorString"},$dynamicRef:{$ref:"#/$defs/uriReferenceString"},$dynamicAnchor:{$ref:"#/$defs/anchorString"},$vocabulary:{type:"object",propertyNames:{$ref:"#/$defs/uriString"},additionalProperties:{type:"boolean"}},$comment:{type:"string"},$defs:{type:"object",additionalProperties:{$dynamicRef:"#meta"}}},$defs:{anchorString:{type:"string",pattern:"^[A-Za-z_][-A-Za-z0-9._]*$"},uriString:{type:"string",format:"uri"},uriReferenceString:{type:"string",format:"uri-reference"}}}});var Qy=ne((eO,uI)=>{uI.exports={$schema:"https://json-schema.org/draft/2020-12/schema",$id:"https://json-schema.org/draft/2020-12/meta/format-annotation",$vocabulary:{"https://json-schema.org/draft/2020-12/vocab/format-annotation":!0},$dynamicAnchor:"meta",title:"Format vocabulary meta-schema for annotation results",type:["object","boolean"],properties:{format:{type:"string"}}}});var ev=ne((tO,hI)=>{hI.exports={$schema:"https://json-schema.org/draft/2020-12/schema",$id:"https://json-schema.org/draft/2020-12/meta/meta-data",$vocabulary:{"https://json-schema.org/draft/2020-12/vocab/meta-data":!0},$dynamicAnchor:"meta",title:"Meta-data vocabulary meta-schema",type:["object","boolean"],properties:{title:{type:"string"},description:{type:"string"},default:!0,deprecated:{type:"boolean",default:!1},readOnly:{type:"boolean",default:!1},writeOnly:{type:"boolean",default:!1},examples:{type:"array",items:!0}}}});var tv=ne((nO,dI)=>{dI.exports={$schema:"https://json-schema.org/draft/2020-12/schema",$id:"https://json-schema.org/draft/2020-12/meta/validation",$vocabulary:{"https://json-schema.org/draft/2020-12/vocab/validation":!0},$dynamicAnchor:"meta",title:"Validation vocabulary meta-schema",type:["object","boolean"],properties:{type:{anyOf:[{$ref:"#/$defs/simpleTypes"},{type:"array",items:{$ref:"#/$defs/simpleTypes"},minItems:1,uniqueItems:!0}]},const:!0,enum:{type:"array",items:!0},multipleOf:{type:"number",exclusiveMinimum:0},maximum:{type:"number"},exclusiveMaximum:{type:"number"},minimum:{type:"number"},exclusiveMinimum:{type:"number"},maxLength:{$ref:"#/$defs/nonNegativeInteger"},minLength:{$ref:"#/$defs/nonNegativeIntegerDefault0"},pattern:{type:"string",format:"regex"},maxItems:{$ref:"#/$defs/nonNegativeInteger"},minItems:{$ref:"#/$defs/nonNegativeIntegerDefault0"},uniqueItems:{type:"boolean",default:!1},maxContains:{$ref:"#/$defs/nonNegativeInteger"},minContains:{$ref:"#/$defs/nonNegativeInteger",default:1},maxProperties:{$ref:"#/$defs/nonNegativeInteger"},minProperties:{$ref:"#/$defs/nonNegativeIntegerDefault0"},required:{$ref:"#/$defs/stringArray"},dependentRequired:{type:"object",additionalProperties:{$ref:"#/$defs/stringArray"}}},$defs:{nonNegativeInteger:{type:"integer",minimum:0},nonNegativeIntegerDefault0:{$ref:"#/$defs/nonNegativeInteger",default:0},simpleTypes:{enum:["array","boolean","integer","null","number","object","string"]},stringArray:{type:"array",items:{type:"string"},uniqueItems:!0,default:[]}}}});var nv=ne(_p=>{"use strict";Object.defineProperty(_p,"__esModule",{value:!0});var fI=jy(),pI=Yy(),mI=Zy(),gI=Ky(),_I=Jy(),yI=Qy(),vI=ev(),xI=tv(),bI=["/properties"];function SI(n){return[fI,pI,mI,gI,_I,e(this,yI),vI,e(this,xI)].forEach(t=>this.addMetaSchema(t,void 0,!1)),this;function e(t,i){return n?t.$dataMetaSchema(i,bI):i}}_p.default=SI});var iv=ne((Mt,vp)=>{"use strict";Object.defineProperty(Mt,"__esModule",{value:!0});Mt.MissingRefError=Mt.ValidationError=Mt.CodeGen=Mt.Name=Mt.nil=Mt.stringify=Mt.str=Mt._=Mt.KeywordCxt=Mt.Ajv2020=void 0;var MI=R0(),EI=Hy(),wI=Xy(),TI=nv(),yp="https://json-schema.org/draft/2020-12/schema",so=class extends MI.default{constructor(e={}){super({...e,dynamicRef:!0,next:!0,unevaluated:!0})}_addVocabularies(){super._addVocabularies(),EI.default.forEach(e=>this.addVocabulary(e)),this.opts.discriminator&&this.addKeyword(wI.default)}_addDefaultMetaSchema(){super._addDefaultMetaSchema();let{$data:e,meta:t}=this.opts;t&&(TI.default.call(this,e),this.refs["http://json-schema.org/schema"]=yp)}defaultMeta(){return this.opts.defaultMeta=super.defaultMeta()||(this.getSchema(yp)?yp:void 0)}};Mt.Ajv2020=so;vp.exports=Mt=so;vp.exports.Ajv2020=so;Object.defineProperty(Mt,"__esModule",{value:!0});Mt.default=so;var AI=xa();Object.defineProperty(Mt,"KeywordCxt",{enumerable:!0,get:function(){return AI.KeywordCxt}});var oo=Ve();Object.defineProperty(Mt,"_",{enumerable:!0,get:function(){return oo._}});Object.defineProperty(Mt,"str",{enumerable:!0,get:function(){return oo.str}});Object.defineProperty(Mt,"stringify",{enumerable:!0,get:function(){return oo.stringify}});Object.defineProperty(Mt,"nil",{enumerable:!0,get:function(){return oo.nil}});Object.defineProperty(Mt,"Name",{enumerable:!0,get:function(){return oo.Name}});Object.defineProperty(Mt,"CodeGen",{enumerable:!0,get:function(){return oo.CodeGen}});var RI=uu();Object.defineProperty(Mt,"ValidationError",{enumerable:!0,get:function(){return RI.default}});var CI=ba();Object.defineProperty(Mt,"MissingRefError",{enumerable:!0,get:function(){return CI.default}})});var or={LEFT:0,MIDDLE:1,RIGHT:2,ROTATE:0,DOLLY:1,PAN:2},ar={ROTATE:0,PAN:1,DOLLY_PAN:2,DOLLY_ROTATE:3},Mm=0,Ih=1,Em=2;var Dh=1,wm=2,mi=3,Ni=0,hn=1,Ln=2,Oi=0,Nr=1,Nh=2,Lh=3,Uh=4,Tm=5,nr=100,Am=101,Rm=102,Cm=103,Pm=104,Im=200,Dm=201,Nm=202,Lm=203,Tc=204,Ac=205,Um=206,Om=207,Fm=208,km=209,Bm=210,zm=211,Vm=212,$m=213,Hm=214,tl=0,nl=1,il=2,Lr=3,rl=4,sl=5,ol=6,al=7,Oh=0,Gm=1,Wm=2,Fi=0,qm=1,Xm=2,jm=3,Ym=4,Zm=5,Km=6,Jm=7;var Fh=300,Br=301,zr=302,cl=303,ll=304,Qo=306,Rc=1e3,tr=1001,Cc=1002,_n=1003,Qm=1004;var ea=1005;var Qn=1006,ul=1007;var cr=1008;var gi=1009,kh=1010,Bh=1011,ks=1012,hl=1013,lr=1014,ti=1015,Bs=1016,dl=1017,fl=1018,zs=1020,zh=35902,Vh=35899,$h=1021,Hh=1022,Vn=1023,Cs=1026,Vs=1027,pl=1028,ml=1029,Gh=1030,gl=1031;var _l=1033,ta=33776,na=33777,ia=33778,ra=33779,yl=35840,vl=35841,xl=35842,bl=35843,Sl=36196,Ml=37492,El=37496,wl=37808,Tl=37809,Al=37810,Rl=37811,Cl=37812,Pl=37813,Il=37814,Dl=37815,Nl=37816,Ll=37817,Ul=37818,Ol=37819,Fl=37820,kl=37821,Bl=36492,zl=36494,Vl=36495,$l=36283,Hl=36284,Gl=36285,Wl=36286;var Ro=2300,Pc=2301,wc=2302,Eh=2400,wh=2401,Th=2402;var eg=3200,tg=3201;var ng=0,ig=1,ki="",Qt="srgb",Ur="srgb-linear",Co="linear",ht="srgb";var Dr=7680;var Ah=519,rg=512,sg=513,og=514,Wh=515,ag=516,cg=517,lg=518,ug=519,Ic=35044;var qh="300 es",Jn=2e3,Po=2001;var li=class{addEventListener(e,t){this._listeners===void 0&&(this._listeners={});let i=this._listeners;i[e]===void 0&&(i[e]=[]),i[e].indexOf(t)===-1&&i[e].push(t)}hasEventListener(e,t){let i=this._listeners;return i===void 0?!1:i[e]!==void 0&&i[e].indexOf(t)!==-1}removeEventListener(e,t){let i=this._listeners;if(i===void 0)return;let r=i[e];if(r!==void 0){let s=r.indexOf(t);s!==-1&&r.splice(s,1)}}dispatchEvent(e){let t=this._listeners;if(t===void 0)return;let i=t[e.type];if(i!==void 0){e.target=this;let r=i.slice(0);for(let s=0,o=r.length;s<o;s++)r[s].call(this,e);e.target=null}}},Kt=["00","01","02","03","04","05","06","07","08","09","0a","0b","0c","0d","0e","0f","10","11","12","13","14","15","16","17","18","19","1a","1b","1c","1d","1e","1f","20","21","22","23","24","25","26","27","28","29","2a","2b","2c","2d","2e","2f","30","31","32","33","34","35","36","37","38","39","3a","3b","3c","3d","3e","3f","40","41","42","43","44","45","46","47","48","49","4a","4b","4c","4d","4e","4f","50","51","52","53","54","55","56","57","58","59","5a","5b","5c","5d","5e","5f","60","61","62","63","64","65","66","67","68","69","6a","6b","6c","6d","6e","6f","70","71","72","73","74","75","76","77","78","79","7a","7b","7c","7d","7e","7f","80","81","82","83","84","85","86","87","88","89","8a","8b","8c","8d","8e","8f","90","91","92","93","94","95","96","97","98","99","9a","9b","9c","9d","9e","9f","a0","a1","a2","a3","a4","a5","a6","a7","a8","a9","aa","ab","ac","ad","ae","af","b0","b1","b2","b3","b4","b5","b6","b7","b8","b9","ba","bb","bc","bd","be","bf","c0","c1","c2","c3","c4","c5","c6","c7","c8","c9","ca","cb","cc","cd","ce","cf","d0","d1","d2","d3","d4","d5","d6","d7","d8","d9","da","db","dc","dd","de","df","e0","e1","e2","e3","e4","e5","e6","e7","e8","e9","ea","eb","ec","ed","ee","ef","f0","f1","f2","f3","f4","f5","f6","f7","f8","f9","fa","fb","fc","fd","fe","ff"],Yp=1234567,To=Math.PI/180,Ps=180/Math.PI;function Ii(){let n=Math.random()*4294967295|0,e=Math.random()*4294967295|0,t=Math.random()*4294967295|0,i=Math.random()*4294967295|0;return(Kt[n&255]+Kt[n>>8&255]+Kt[n>>16&255]+Kt[n>>24&255]+"-"+Kt[e&255]+Kt[e>>8&255]+"-"+Kt[e>>16&15|64]+Kt[e>>24&255]+"-"+Kt[t&63|128]+Kt[t>>8&255]+"-"+Kt[t>>16&255]+Kt[t>>24&255]+Kt[i&255]+Kt[i>>8&255]+Kt[i>>16&255]+Kt[i>>24&255]).toLowerCase()}function je(n,e,t){return Math.max(e,Math.min(t,n))}function Xh(n,e){return(n%e+e)%e}function px(n,e,t,i,r){return i+(n-e)*(r-i)/(t-e)}function mx(n,e,t){return n!==e?(t-n)/(e-n):0}function Ao(n,e,t){return(1-t)*n+t*e}function gx(n,e,t,i){return Ao(n,e,1-Math.exp(-t*i))}function _x(n,e=1){return e-Math.abs(Xh(n,e*2)-e)}function yx(n,e,t){return n<=e?0:n>=t?1:(n=(n-e)/(t-e),n*n*(3-2*n))}function vx(n,e,t){return n<=e?0:n>=t?1:(n=(n-e)/(t-e),n*n*n*(n*(n*6-15)+10))}function xx(n,e){return n+Math.floor(Math.random()*(e-n+1))}function bx(n,e){return n+Math.random()*(e-n)}function Sx(n){return n*(.5-Math.random())}function Mx(n){n!==void 0&&(Yp=n);let e=Yp+=1831565813;return e=Math.imul(e^e>>>15,e|1),e^=e+Math.imul(e^e>>>7,e|61),((e^e>>>14)>>>0)/4294967296}function Ex(n){return n*To}function wx(n){return n*Ps}function Tx(n){return(n&n-1)===0&&n!==0}function Ax(n){return Math.pow(2,Math.ceil(Math.log(n)/Math.LN2))}function Rx(n){return Math.pow(2,Math.floor(Math.log(n)/Math.LN2))}function Cx(n,e,t,i,r){let s=Math.cos,o=Math.sin,a=s(t/2),c=o(t/2),l=s((e+i)/2),u=o((e+i)/2),d=s((e-i)/2),f=o((e-i)/2),p=s((i-e)/2),_=o((i-e)/2);switch(r){case"XYX":n.set(a*u,c*d,c*f,a*l);break;case"YZY":n.set(c*f,a*u,c*d,a*l);break;case"ZXZ":n.set(c*d,c*f,a*u,a*l);break;case"XZX":n.set(a*u,c*_,c*p,a*l);break;case"YXY":n.set(c*p,a*u,c*_,a*l);break;case"ZYZ":n.set(c*_,c*p,a*u,a*l);break;default:console.warn("THREE.MathUtils: .setQuaternionFromProperEuler() encountered an unknown order: "+r)}}function Kn(n,e){switch(e.constructor){case Float32Array:return n;case Uint32Array:return n/4294967295;case Uint16Array:return n/65535;case Uint8Array:return n/255;case Int32Array:return Math.max(n/2147483647,-1);case Int16Array:return Math.max(n/32767,-1);case Int8Array:return Math.max(n/127,-1);default:throw new Error("Invalid component type.")}}function ut(n,e){switch(e.constructor){case Float32Array:return n;case Uint32Array:return Math.round(n*4294967295);case Uint16Array:return Math.round(n*65535);case Uint8Array:return Math.round(n*255);case Int32Array:return Math.round(n*2147483647);case Int16Array:return Math.round(n*32767);case Int8Array:return Math.round(n*127);default:throw new Error("Invalid component type.")}}var sa={DEG2RAD:To,RAD2DEG:Ps,generateUUID:Ii,clamp:je,euclideanModulo:Xh,mapLinear:px,inverseLerp:mx,lerp:Ao,damp:gx,pingpong:_x,smoothstep:yx,smootherstep:vx,randInt:xx,randFloat:bx,randFloatSpread:Sx,seededRandom:Mx,degToRad:Ex,radToDeg:wx,isPowerOfTwo:Tx,ceilPowerOfTwo:Ax,floorPowerOfTwo:Rx,setQuaternionFromProperEuler:Cx,normalize:ut,denormalize:Kn},Re=class n{constructor(e=0,t=0){n.prototype.isVector2=!0,this.x=e,this.y=t}get width(){return this.x}set width(e){this.x=e}get height(){return this.y}set height(e){this.y=e}set(e,t){return this.x=e,this.y=t,this}setScalar(e){return this.x=e,this.y=e,this}setX(e){return this.x=e,this}setY(e){return this.y=e,this}setComponent(e,t){switch(e){case 0:this.x=t;break;case 1:this.y=t;break;default:throw new Error("index is out of range: "+e)}return this}getComponent(e){switch(e){case 0:return this.x;case 1:return this.y;default:throw new Error("index is out of range: "+e)}}clone(){return new this.constructor(this.x,this.y)}copy(e){return this.x=e.x,this.y=e.y,this}add(e){return this.x+=e.x,this.y+=e.y,this}addScalar(e){return this.x+=e,this.y+=e,this}addVectors(e,t){return this.x=e.x+t.x,this.y=e.y+t.y,this}addScaledVector(e,t){return this.x+=e.x*t,this.y+=e.y*t,this}sub(e){return this.x-=e.x,this.y-=e.y,this}subScalar(e){return this.x-=e,this.y-=e,this}subVectors(e,t){return this.x=e.x-t.x,this.y=e.y-t.y,this}multiply(e){return this.x*=e.x,this.y*=e.y,this}multiplyScalar(e){return this.x*=e,this.y*=e,this}divide(e){return this.x/=e.x,this.y/=e.y,this}divideScalar(e){return this.multiplyScalar(1/e)}applyMatrix3(e){let t=this.x,i=this.y,r=e.elements;return this.x=r[0]*t+r[3]*i+r[6],this.y=r[1]*t+r[4]*i+r[7],this}min(e){return this.x=Math.min(this.x,e.x),this.y=Math.min(this.y,e.y),this}max(e){return this.x=Math.max(this.x,e.x),this.y=Math.max(this.y,e.y),this}clamp(e,t){return this.x=je(this.x,e.x,t.x),this.y=je(this.y,e.y,t.y),this}clampScalar(e,t){return this.x=je(this.x,e,t),this.y=je(this.y,e,t),this}clampLength(e,t){let i=this.length();return this.divideScalar(i||1).multiplyScalar(je(i,e,t))}floor(){return this.x=Math.floor(this.x),this.y=Math.floor(this.y),this}ceil(){return this.x=Math.ceil(this.x),this.y=Math.ceil(this.y),this}round(){return this.x=Math.round(this.x),this.y=Math.round(this.y),this}roundToZero(){return this.x=Math.trunc(this.x),this.y=Math.trunc(this.y),this}negate(){return this.x=-this.x,this.y=-this.y,this}dot(e){return this.x*e.x+this.y*e.y}cross(e){return this.x*e.y-this.y*e.x}lengthSq(){return this.x*this.x+this.y*this.y}length(){return Math.sqrt(this.x*this.x+this.y*this.y)}manhattanLength(){return Math.abs(this.x)+Math.abs(this.y)}normalize(){return this.divideScalar(this.length()||1)}angle(){return Math.atan2(-this.y,-this.x)+Math.PI}angleTo(e){let t=Math.sqrt(this.lengthSq()*e.lengthSq());if(t===0)return Math.PI/2;let i=this.dot(e)/t;return Math.acos(je(i,-1,1))}distanceTo(e){return Math.sqrt(this.distanceToSquared(e))}distanceToSquared(e){let t=this.x-e.x,i=this.y-e.y;return t*t+i*i}manhattanDistanceTo(e){return Math.abs(this.x-e.x)+Math.abs(this.y-e.y)}setLength(e){return this.normalize().multiplyScalar(e)}lerp(e,t){return this.x+=(e.x-this.x)*t,this.y+=(e.y-this.y)*t,this}lerpVectors(e,t,i){return this.x=e.x+(t.x-e.x)*i,this.y=e.y+(t.y-e.y)*i,this}equals(e){return e.x===this.x&&e.y===this.y}fromArray(e,t=0){return this.x=e[t],this.y=e[t+1],this}toArray(e=[],t=0){return e[t]=this.x,e[t+1]=this.y,e}fromBufferAttribute(e,t){return this.x=e.getX(t),this.y=e.getY(t),this}rotateAround(e,t){let i=Math.cos(t),r=Math.sin(t),s=this.x-e.x,o=this.y-e.y;return this.x=s*i-o*r+e.x,this.y=s*r+o*i+e.y,this}random(){return this.x=Math.random(),this.y=Math.random(),this}*[Symbol.iterator](){yield this.x,yield this.y}},yn=class{constructor(e=0,t=0,i=0,r=1){this.isQuaternion=!0,this._x=e,this._y=t,this._z=i,this._w=r}static slerpFlat(e,t,i,r,s,o,a){let c=i[r+0],l=i[r+1],u=i[r+2],d=i[r+3],f=s[o+0],p=s[o+1],_=s[o+2],g=s[o+3];if(a===0){e[t+0]=c,e[t+1]=l,e[t+2]=u,e[t+3]=d;return}if(a===1){e[t+0]=f,e[t+1]=p,e[t+2]=_,e[t+3]=g;return}if(d!==g||c!==f||l!==p||u!==_){let m=1-a,h=c*f+l*p+u*_+d*g,y=h>=0?1:-1,x=1-h*h;if(x>Number.EPSILON){let w=Math.sqrt(x),A=Math.atan2(w,h*y);m=Math.sin(m*A)/w,a=Math.sin(a*A)/w}let v=a*y;if(c=c*m+f*v,l=l*m+p*v,u=u*m+_*v,d=d*m+g*v,m===1-a){let w=1/Math.sqrt(c*c+l*l+u*u+d*d);c*=w,l*=w,u*=w,d*=w}}e[t]=c,e[t+1]=l,e[t+2]=u,e[t+3]=d}static multiplyQuaternionsFlat(e,t,i,r,s,o){let a=i[r],c=i[r+1],l=i[r+2],u=i[r+3],d=s[o],f=s[o+1],p=s[o+2],_=s[o+3];return e[t]=a*_+u*d+c*p-l*f,e[t+1]=c*_+u*f+l*d-a*p,e[t+2]=l*_+u*p+a*f-c*d,e[t+3]=u*_-a*d-c*f-l*p,e}get x(){return this._x}set x(e){this._x=e,this._onChangeCallback()}get y(){return this._y}set y(e){this._y=e,this._onChangeCallback()}get z(){return this._z}set z(e){this._z=e,this._onChangeCallback()}get w(){return this._w}set w(e){this._w=e,this._onChangeCallback()}set(e,t,i,r){return this._x=e,this._y=t,this._z=i,this._w=r,this._onChangeCallback(),this}clone(){return new this.constructor(this._x,this._y,this._z,this._w)}copy(e){return this._x=e.x,this._y=e.y,this._z=e.z,this._w=e.w,this._onChangeCallback(),this}setFromEuler(e,t=!0){let i=e._x,r=e._y,s=e._z,o=e._order,a=Math.cos,c=Math.sin,l=a(i/2),u=a(r/2),d=a(s/2),f=c(i/2),p=c(r/2),_=c(s/2);switch(o){case"XYZ":this._x=f*u*d+l*p*_,this._y=l*p*d-f*u*_,this._z=l*u*_+f*p*d,this._w=l*u*d-f*p*_;break;case"YXZ":this._x=f*u*d+l*p*_,this._y=l*p*d-f*u*_,this._z=l*u*_-f*p*d,this._w=l*u*d+f*p*_;break;case"ZXY":this._x=f*u*d-l*p*_,this._y=l*p*d+f*u*_,this._z=l*u*_+f*p*d,this._w=l*u*d-f*p*_;break;case"ZYX":this._x=f*u*d-l*p*_,this._y=l*p*d+f*u*_,this._z=l*u*_-f*p*d,this._w=l*u*d+f*p*_;break;case"YZX":this._x=f*u*d+l*p*_,this._y=l*p*d+f*u*_,this._z=l*u*_-f*p*d,this._w=l*u*d-f*p*_;break;case"XZY":this._x=f*u*d-l*p*_,this._y=l*p*d-f*u*_,this._z=l*u*_+f*p*d,this._w=l*u*d+f*p*_;break;default:console.warn("THREE.Quaternion: .setFromEuler() encountered an unknown order: "+o)}return t===!0&&this._onChangeCallback(),this}setFromAxisAngle(e,t){let i=t/2,r=Math.sin(i);return this._x=e.x*r,this._y=e.y*r,this._z=e.z*r,this._w=Math.cos(i),this._onChangeCallback(),this}setFromRotationMatrix(e){let t=e.elements,i=t[0],r=t[4],s=t[8],o=t[1],a=t[5],c=t[9],l=t[2],u=t[6],d=t[10],f=i+a+d;if(f>0){let p=.5/Math.sqrt(f+1);this._w=.25/p,this._x=(u-c)*p,this._y=(s-l)*p,this._z=(o-r)*p}else if(i>a&&i>d){let p=2*Math.sqrt(1+i-a-d);this._w=(u-c)/p,this._x=.25*p,this._y=(r+o)/p,this._z=(s+l)/p}else if(a>d){let p=2*Math.sqrt(1+a-i-d);this._w=(s-l)/p,this._x=(r+o)/p,this._y=.25*p,this._z=(c+u)/p}else{let p=2*Math.sqrt(1+d-i-a);this._w=(o-r)/p,this._x=(s+l)/p,this._y=(c+u)/p,this._z=.25*p}return this._onChangeCallback(),this}setFromUnitVectors(e,t){let i=e.dot(t)+1;return i<1e-8?(i=0,Math.abs(e.x)>Math.abs(e.z)?(this._x=-e.y,this._y=e.x,this._z=0,this._w=i):(this._x=0,this._y=-e.z,this._z=e.y,this._w=i)):(this._x=e.y*t.z-e.z*t.y,this._y=e.z*t.x-e.x*t.z,this._z=e.x*t.y-e.y*t.x,this._w=i),this.normalize()}angleTo(e){return 2*Math.acos(Math.abs(je(this.dot(e),-1,1)))}rotateTowards(e,t){let i=this.angleTo(e);if(i===0)return this;let r=Math.min(1,t/i);return this.slerp(e,r),this}identity(){return this.set(0,0,0,1)}invert(){return this.conjugate()}conjugate(){return this._x*=-1,this._y*=-1,this._z*=-1,this._onChangeCallback(),this}dot(e){return this._x*e._x+this._y*e._y+this._z*e._z+this._w*e._w}lengthSq(){return this._x*this._x+this._y*this._y+this._z*this._z+this._w*this._w}length(){return Math.sqrt(this._x*this._x+this._y*this._y+this._z*this._z+this._w*this._w)}normalize(){let e=this.length();return e===0?(this._x=0,this._y=0,this._z=0,this._w=1):(e=1/e,this._x=this._x*e,this._y=this._y*e,this._z=this._z*e,this._w=this._w*e),this._onChangeCallback(),this}multiply(e){return this.multiplyQuaternions(this,e)}premultiply(e){return this.multiplyQuaternions(e,this)}multiplyQuaternions(e,t){let i=e._x,r=e._y,s=e._z,o=e._w,a=t._x,c=t._y,l=t._z,u=t._w;return this._x=i*u+o*a+r*l-s*c,this._y=r*u+o*c+s*a-i*l,this._z=s*u+o*l+i*c-r*a,this._w=o*u-i*a-r*c-s*l,this._onChangeCallback(),this}slerp(e,t){if(t===0)return this;if(t===1)return this.copy(e);let i=this._x,r=this._y,s=this._z,o=this._w,a=o*e._w+i*e._x+r*e._y+s*e._z;if(a<0?(this._w=-e._w,this._x=-e._x,this._y=-e._y,this._z=-e._z,a=-a):this.copy(e),a>=1)return this._w=o,this._x=i,this._y=r,this._z=s,this;let c=1-a*a;if(c<=Number.EPSILON){let p=1-t;return this._w=p*o+t*this._w,this._x=p*i+t*this._x,this._y=p*r+t*this._y,this._z=p*s+t*this._z,this.normalize(),this}let l=Math.sqrt(c),u=Math.atan2(l,a),d=Math.sin((1-t)*u)/l,f=Math.sin(t*u)/l;return this._w=o*d+this._w*f,this._x=i*d+this._x*f,this._y=r*d+this._y*f,this._z=s*d+this._z*f,this._onChangeCallback(),this}slerpQuaternions(e,t,i){return this.copy(e).slerp(t,i)}random(){let e=2*Math.PI*Math.random(),t=2*Math.PI*Math.random(),i=Math.random(),r=Math.sqrt(1-i),s=Math.sqrt(i);return this.set(r*Math.sin(e),r*Math.cos(e),s*Math.sin(t),s*Math.cos(t))}equals(e){return e._x===this._x&&e._y===this._y&&e._z===this._z&&e._w===this._w}fromArray(e,t=0){return this._x=e[t],this._y=e[t+1],this._z=e[t+2],this._w=e[t+3],this._onChangeCallback(),this}toArray(e=[],t=0){return e[t]=this._x,e[t+1]=this._y,e[t+2]=this._z,e[t+3]=this._w,e}fromBufferAttribute(e,t){return this._x=e.getX(t),this._y=e.getY(t),this._z=e.getZ(t),this._w=e.getW(t),this._onChangeCallback(),this}toJSON(){return this.toArray()}_onChange(e){return this._onChangeCallback=e,this}_onChangeCallback(){}*[Symbol.iterator](){yield this._x,yield this._y,yield this._z,yield this._w}},D=class n{constructor(e=0,t=0,i=0){n.prototype.isVector3=!0,this.x=e,this.y=t,this.z=i}set(e,t,i){return i===void 0&&(i=this.z),this.x=e,this.y=t,this.z=i,this}setScalar(e){return this.x=e,this.y=e,this.z=e,this}setX(e){return this.x=e,this}setY(e){return this.y=e,this}setZ(e){return this.z=e,this}setComponent(e,t){switch(e){case 0:this.x=t;break;case 1:this.y=t;break;case 2:this.z=t;break;default:throw new Error("index is out of range: "+e)}return this}getComponent(e){switch(e){case 0:return this.x;case 1:return this.y;case 2:return this.z;default:throw new Error("index is out of range: "+e)}}clone(){return new this.constructor(this.x,this.y,this.z)}copy(e){return this.x=e.x,this.y=e.y,this.z=e.z,this}add(e){return this.x+=e.x,this.y+=e.y,this.z+=e.z,this}addScalar(e){return this.x+=e,this.y+=e,this.z+=e,this}addVectors(e,t){return this.x=e.x+t.x,this.y=e.y+t.y,this.z=e.z+t.z,this}addScaledVector(e,t){return this.x+=e.x*t,this.y+=e.y*t,this.z+=e.z*t,this}sub(e){return this.x-=e.x,this.y-=e.y,this.z-=e.z,this}subScalar(e){return this.x-=e,this.y-=e,this.z-=e,this}subVectors(e,t){return this.x=e.x-t.x,this.y=e.y-t.y,this.z=e.z-t.z,this}multiply(e){return this.x*=e.x,this.y*=e.y,this.z*=e.z,this}multiplyScalar(e){return this.x*=e,this.y*=e,this.z*=e,this}multiplyVectors(e,t){return this.x=e.x*t.x,this.y=e.y*t.y,this.z=e.z*t.z,this}applyEuler(e){return this.applyQuaternion(Zp.setFromEuler(e))}applyAxisAngle(e,t){return this.applyQuaternion(Zp.setFromAxisAngle(e,t))}applyMatrix3(e){let t=this.x,i=this.y,r=this.z,s=e.elements;return this.x=s[0]*t+s[3]*i+s[6]*r,this.y=s[1]*t+s[4]*i+s[7]*r,this.z=s[2]*t+s[5]*i+s[8]*r,this}applyNormalMatrix(e){return this.applyMatrix3(e).normalize()}applyMatrix4(e){let t=this.x,i=this.y,r=this.z,s=e.elements,o=1/(s[3]*t+s[7]*i+s[11]*r+s[15]);return this.x=(s[0]*t+s[4]*i+s[8]*r+s[12])*o,this.y=(s[1]*t+s[5]*i+s[9]*r+s[13])*o,this.z=(s[2]*t+s[6]*i+s[10]*r+s[14])*o,this}applyQuaternion(e){let t=this.x,i=this.y,r=this.z,s=e.x,o=e.y,a=e.z,c=e.w,l=2*(o*r-a*i),u=2*(a*t-s*r),d=2*(s*i-o*t);return this.x=t+c*l+o*d-a*u,this.y=i+c*u+a*l-s*d,this.z=r+c*d+s*u-o*l,this}project(e){return this.applyMatrix4(e.matrixWorldInverse).applyMatrix4(e.projectionMatrix)}unproject(e){return this.applyMatrix4(e.projectionMatrixInverse).applyMatrix4(e.matrixWorld)}transformDirection(e){let t=this.x,i=this.y,r=this.z,s=e.elements;return this.x=s[0]*t+s[4]*i+s[8]*r,this.y=s[1]*t+s[5]*i+s[9]*r,this.z=s[2]*t+s[6]*i+s[10]*r,this.normalize()}divide(e){return this.x/=e.x,this.y/=e.y,this.z/=e.z,this}divideScalar(e){return this.multiplyScalar(1/e)}min(e){return this.x=Math.min(this.x,e.x),this.y=Math.min(this.y,e.y),this.z=Math.min(this.z,e.z),this}max(e){return this.x=Math.max(this.x,e.x),this.y=Math.max(this.y,e.y),this.z=Math.max(this.z,e.z),this}clamp(e,t){return this.x=je(this.x,e.x,t.x),this.y=je(this.y,e.y,t.y),this.z=je(this.z,e.z,t.z),this}clampScalar(e,t){return this.x=je(this.x,e,t),this.y=je(this.y,e,t),this.z=je(this.z,e,t),this}clampLength(e,t){let i=this.length();return this.divideScalar(i||1).multiplyScalar(je(i,e,t))}floor(){return this.x=Math.floor(this.x),this.y=Math.floor(this.y),this.z=Math.floor(this.z),this}ceil(){return this.x=Math.ceil(this.x),this.y=Math.ceil(this.y),this.z=Math.ceil(this.z),this}round(){return this.x=Math.round(this.x),this.y=Math.round(this.y),this.z=Math.round(this.z),this}roundToZero(){return this.x=Math.trunc(this.x),this.y=Math.trunc(this.y),this.z=Math.trunc(this.z),this}negate(){return this.x=-this.x,this.y=-this.y,this.z=-this.z,this}dot(e){return this.x*e.x+this.y*e.y+this.z*e.z}lengthSq(){return this.x*this.x+this.y*this.y+this.z*this.z}length(){return Math.sqrt(this.x*this.x+this.y*this.y+this.z*this.z)}manhattanLength(){return Math.abs(this.x)+Math.abs(this.y)+Math.abs(this.z)}normalize(){return this.divideScalar(this.length()||1)}setLength(e){return this.normalize().multiplyScalar(e)}lerp(e,t){return this.x+=(e.x-this.x)*t,this.y+=(e.y-this.y)*t,this.z+=(e.z-this.z)*t,this}lerpVectors(e,t,i){return this.x=e.x+(t.x-e.x)*i,this.y=e.y+(t.y-e.y)*i,this.z=e.z+(t.z-e.z)*i,this}cross(e){return this.crossVectors(this,e)}crossVectors(e,t){let i=e.x,r=e.y,s=e.z,o=t.x,a=t.y,c=t.z;return this.x=r*c-s*a,this.y=s*o-i*c,this.z=i*a-r*o,this}projectOnVector(e){let t=e.lengthSq();if(t===0)return this.set(0,0,0);let i=e.dot(this)/t;return this.copy(e).multiplyScalar(i)}projectOnPlane(e){return th.copy(this).projectOnVector(e),this.sub(th)}reflect(e){return this.sub(th.copy(e).multiplyScalar(2*this.dot(e)))}angleTo(e){let t=Math.sqrt(this.lengthSq()*e.lengthSq());if(t===0)return Math.PI/2;let i=this.dot(e)/t;return Math.acos(je(i,-1,1))}distanceTo(e){return Math.sqrt(this.distanceToSquared(e))}distanceToSquared(e){let t=this.x-e.x,i=this.y-e.y,r=this.z-e.z;return t*t+i*i+r*r}manhattanDistanceTo(e){return Math.abs(this.x-e.x)+Math.abs(this.y-e.y)+Math.abs(this.z-e.z)}setFromSpherical(e){return this.setFromSphericalCoords(e.radius,e.phi,e.theta)}setFromSphericalCoords(e,t,i){let r=Math.sin(t)*e;return this.x=r*Math.sin(i),this.y=Math.cos(t)*e,this.z=r*Math.cos(i),this}setFromCylindrical(e){return this.setFromCylindricalCoords(e.radius,e.theta,e.y)}setFromCylindricalCoords(e,t,i){return this.x=e*Math.sin(t),this.y=i,this.z=e*Math.cos(t),this}setFromMatrixPosition(e){let t=e.elements;return this.x=t[12],this.y=t[13],this.z=t[14],this}setFromMatrixScale(e){let t=this.setFromMatrixColumn(e,0).length(),i=this.setFromMatrixColumn(e,1).length(),r=this.setFromMatrixColumn(e,2).length();return this.x=t,this.y=i,this.z=r,this}setFromMatrixColumn(e,t){return this.fromArray(e.elements,t*4)}setFromMatrix3Column(e,t){return this.fromArray(e.elements,t*3)}setFromEuler(e){return this.x=e._x,this.y=e._y,this.z=e._z,this}setFromColor(e){return this.x=e.r,this.y=e.g,this.z=e.b,this}equals(e){return e.x===this.x&&e.y===this.y&&e.z===this.z}fromArray(e,t=0){return this.x=e[t],this.y=e[t+1],this.z=e[t+2],this}toArray(e=[],t=0){return e[t]=this.x,e[t+1]=this.y,e[t+2]=this.z,e}fromBufferAttribute(e,t){return this.x=e.getX(t),this.y=e.getY(t),this.z=e.getZ(t),this}random(){return this.x=Math.random(),this.y=Math.random(),this.z=Math.random(),this}randomDirection(){let e=Math.random()*Math.PI*2,t=Math.random()*2-1,i=Math.sqrt(1-t*t);return this.x=i*Math.cos(e),this.y=t,this.z=i*Math.sin(e),this}*[Symbol.iterator](){yield this.x,yield this.y,yield this.z}},th=new D,Zp=new yn,ze=class n{constructor(e,t,i,r,s,o,a,c,l){n.prototype.isMatrix3=!0,this.elements=[1,0,0,0,1,0,0,0,1],e!==void 0&&this.set(e,t,i,r,s,o,a,c,l)}set(e,t,i,r,s,o,a,c,l){let u=this.elements;return u[0]=e,u[1]=r,u[2]=a,u[3]=t,u[4]=s,u[5]=c,u[6]=i,u[7]=o,u[8]=l,this}identity(){return this.set(1,0,0,0,1,0,0,0,1),this}copy(e){let t=this.elements,i=e.elements;return t[0]=i[0],t[1]=i[1],t[2]=i[2],t[3]=i[3],t[4]=i[4],t[5]=i[5],t[6]=i[6],t[7]=i[7],t[8]=i[8],this}extractBasis(e,t,i){return e.setFromMatrix3Column(this,0),t.setFromMatrix3Column(this,1),i.setFromMatrix3Column(this,2),this}setFromMatrix4(e){let t=e.elements;return this.set(t[0],t[4],t[8],t[1],t[5],t[9],t[2],t[6],t[10]),this}multiply(e){return this.multiplyMatrices(this,e)}premultiply(e){return this.multiplyMatrices(e,this)}multiplyMatrices(e,t){let i=e.elements,r=t.elements,s=this.elements,o=i[0],a=i[3],c=i[6],l=i[1],u=i[4],d=i[7],f=i[2],p=i[5],_=i[8],g=r[0],m=r[3],h=r[6],y=r[1],x=r[4],v=r[7],w=r[2],A=r[5],C=r[8];return s[0]=o*g+a*y+c*w,s[3]=o*m+a*x+c*A,s[6]=o*h+a*v+c*C,s[1]=l*g+u*y+d*w,s[4]=l*m+u*x+d*A,s[7]=l*h+u*v+d*C,s[2]=f*g+p*y+_*w,s[5]=f*m+p*x+_*A,s[8]=f*h+p*v+_*C,this}multiplyScalar(e){let t=this.elements;return t[0]*=e,t[3]*=e,t[6]*=e,t[1]*=e,t[4]*=e,t[7]*=e,t[2]*=e,t[5]*=e,t[8]*=e,this}determinant(){let e=this.elements,t=e[0],i=e[1],r=e[2],s=e[3],o=e[4],a=e[5],c=e[6],l=e[7],u=e[8];return t*o*u-t*a*l-i*s*u+i*a*c+r*s*l-r*o*c}invert(){let e=this.elements,t=e[0],i=e[1],r=e[2],s=e[3],o=e[4],a=e[5],c=e[6],l=e[7],u=e[8],d=u*o-a*l,f=a*c-u*s,p=l*s-o*c,_=t*d+i*f+r*p;if(_===0)return this.set(0,0,0,0,0,0,0,0,0);let g=1/_;return e[0]=d*g,e[1]=(r*l-u*i)*g,e[2]=(a*i-r*o)*g,e[3]=f*g,e[4]=(u*t-r*c)*g,e[5]=(r*s-a*t)*g,e[6]=p*g,e[7]=(i*c-l*t)*g,e[8]=(o*t-i*s)*g,this}transpose(){let e,t=this.elements;return e=t[1],t[1]=t[3],t[3]=e,e=t[2],t[2]=t[6],t[6]=e,e=t[5],t[5]=t[7],t[7]=e,this}getNormalMatrix(e){return this.setFromMatrix4(e).invert().transpose()}transposeIntoArray(e){let t=this.elements;return e[0]=t[0],e[1]=t[3],e[2]=t[6],e[3]=t[1],e[4]=t[4],e[5]=t[7],e[6]=t[2],e[7]=t[5],e[8]=t[8],this}setUvTransform(e,t,i,r,s,o,a){let c=Math.cos(s),l=Math.sin(s);return this.set(i*c,i*l,-i*(c*o+l*a)+o+e,-r*l,r*c,-r*(-l*o+c*a)+a+t,0,0,1),this}scale(e,t){return this.premultiply(nh.makeScale(e,t)),this}rotate(e){return this.premultiply(nh.makeRotation(-e)),this}translate(e,t){return this.premultiply(nh.makeTranslation(e,t)),this}makeTranslation(e,t){return e.isVector2?this.set(1,0,e.x,0,1,e.y,0,0,1):this.set(1,0,e,0,1,t,0,0,1),this}makeRotation(e){let t=Math.cos(e),i=Math.sin(e);return this.set(t,-i,0,i,t,0,0,0,1),this}makeScale(e,t){return this.set(e,0,0,0,t,0,0,0,1),this}equals(e){let t=this.elements,i=e.elements;for(let r=0;r<9;r++)if(t[r]!==i[r])return!1;return!0}fromArray(e,t=0){for(let i=0;i<9;i++)this.elements[i]=e[i+t];return this}toArray(e=[],t=0){let i=this.elements;return e[t]=i[0],e[t+1]=i[1],e[t+2]=i[2],e[t+3]=i[3],e[t+4]=i[4],e[t+5]=i[5],e[t+6]=i[6],e[t+7]=i[7],e[t+8]=i[8],e}clone(){return new this.constructor().fromArray(this.elements)}},nh=new ze;function jh(n){for(let e=n.length-1;e>=0;--e)if(n[e]>=65535)return!0;return!1}function Io(n){return document.createElementNS("http://www.w3.org/1999/xhtml",n)}function hg(){let n=Io("canvas");return n.style.display="block",n}var Kp={};function Is(n){n in Kp||(Kp[n]=!0,console.warn(n))}function dg(n,e,t){return new Promise(function(i,r){function s(){switch(n.clientWaitSync(e,n.SYNC_FLUSH_COMMANDS_BIT,0)){case n.WAIT_FAILED:r();break;case n.TIMEOUT_EXPIRED:setTimeout(s,t);break;default:i()}}setTimeout(s,t)})}var Jp=new ze().set(.4123908,.3575843,.1804808,.212639,.7151687,.0721923,.0193308,.1191948,.9505322),Qp=new ze().set(3.2409699,-1.5373832,-.4986108,-.9692436,1.8759675,.0415551,.0556301,-.203977,1.0569715);function Px(){let n={enabled:!0,workingColorSpace:Ur,spaces:{},convert:function(r,s,o){return this.enabled===!1||s===o||!s||!o||(this.spaces[s].transfer===ht&&(r.r=Di(r.r),r.g=Di(r.g),r.b=Di(r.b)),this.spaces[s].primaries!==this.spaces[o].primaries&&(r.applyMatrix3(this.spaces[s].toXYZ),r.applyMatrix3(this.spaces[o].fromXYZ)),this.spaces[o].transfer===ht&&(r.r=Rs(r.r),r.g=Rs(r.g),r.b=Rs(r.b))),r},workingToColorSpace:function(r,s){return this.convert(r,this.workingColorSpace,s)},colorSpaceToWorking:function(r,s){return this.convert(r,s,this.workingColorSpace)},getPrimaries:function(r){return this.spaces[r].primaries},getTransfer:function(r){return r===ki?Co:this.spaces[r].transfer},getToneMappingMode:function(r){return this.spaces[r].outputColorSpaceConfig.toneMappingMode||"standard"},getLuminanceCoefficients:function(r,s=this.workingColorSpace){return r.fromArray(this.spaces[s].luminanceCoefficients)},define:function(r){Object.assign(this.spaces,r)},_getMatrix:function(r,s,o){return r.copy(this.spaces[s].toXYZ).multiply(this.spaces[o].fromXYZ)},_getDrawingBufferColorSpace:function(r){return this.spaces[r].outputColorSpaceConfig.drawingBufferColorSpace},_getUnpackColorSpace:function(r=this.workingColorSpace){return this.spaces[r].workingColorSpaceConfig.unpackColorSpace},fromWorkingColorSpace:function(r,s){return Is("THREE.ColorManagement: .fromWorkingColorSpace() has been renamed to .workingToColorSpace()."),n.workingToColorSpace(r,s)},toWorkingColorSpace:function(r,s){return Is("THREE.ColorManagement: .toWorkingColorSpace() has been renamed to .colorSpaceToWorking()."),n.colorSpaceToWorking(r,s)}},e=[.64,.33,.3,.6,.15,.06],t=[.2126,.7152,.0722],i=[.3127,.329];return n.define({[Ur]:{primaries:e,whitePoint:i,transfer:Co,toXYZ:Jp,fromXYZ:Qp,luminanceCoefficients:t,workingColorSpaceConfig:{unpackColorSpace:Qt},outputColorSpaceConfig:{drawingBufferColorSpace:Qt}},[Qt]:{primaries:e,whitePoint:i,transfer:ht,toXYZ:Jp,fromXYZ:Qp,luminanceCoefficients:t,outputColorSpaceConfig:{drawingBufferColorSpace:Qt}}}),n}var rt=Px();function Di(n){return n<.04045?n*.0773993808:Math.pow(n*.9478672986+.0521327014,2.4)}function Rs(n){return n<.0031308?n*12.92:1.055*Math.pow(n,.41666)-.055}var hs,Dc=class{static getDataURL(e,t="image/png"){if(/^data:/i.test(e.src)||typeof HTMLCanvasElement>"u")return e.src;let i;if(e instanceof HTMLCanvasElement)i=e;else{hs===void 0&&(hs=Io("canvas")),hs.width=e.width,hs.height=e.height;let r=hs.getContext("2d");e instanceof ImageData?r.putImageData(e,0,0):r.drawImage(e,0,0,e.width,e.height),i=hs}return i.toDataURL(t)}static sRGBToLinear(e){if(typeof HTMLImageElement<"u"&&e instanceof HTMLImageElement||typeof HTMLCanvasElement<"u"&&e instanceof HTMLCanvasElement||typeof ImageBitmap<"u"&&e instanceof ImageBitmap){let t=Io("canvas");t.width=e.width,t.height=e.height;let i=t.getContext("2d");i.drawImage(e,0,0,e.width,e.height);let r=i.getImageData(0,0,e.width,e.height),s=r.data;for(let o=0;o<s.length;o++)s[o]=Di(s[o]/255)*255;return i.putImageData(r,0,0),t}else if(e.data){let t=e.data.slice(0);for(let i=0;i<t.length;i++)t instanceof Uint8Array||t instanceof Uint8ClampedArray?t[i]=Math.floor(Di(t[i]/255)*255):t[i]=Di(t[i]);return{data:t,width:e.width,height:e.height}}else return console.warn("THREE.ImageUtils.sRGBToLinear(): Unsupported image type. No color space conversion applied."),e}},Ix=0,Ds=class{constructor(e=null){this.isSource=!0,Object.defineProperty(this,"id",{value:Ix++}),this.uuid=Ii(),this.data=e,this.dataReady=!0,this.version=0}getSize(e){let t=this.data;return typeof HTMLVideoElement<"u"&&t instanceof HTMLVideoElement?e.set(t.videoWidth,t.videoHeight,0):t instanceof VideoFrame?e.set(t.displayHeight,t.displayWidth,0):t!==null?e.set(t.width,t.height,t.depth||0):e.set(0,0,0),e}set needsUpdate(e){e===!0&&this.version++}toJSON(e){let t=e===void 0||typeof e=="string";if(!t&&e.images[this.uuid]!==void 0)return e.images[this.uuid];let i={uuid:this.uuid,url:""},r=this.data;if(r!==null){let s;if(Array.isArray(r)){s=[];for(let o=0,a=r.length;o<a;o++)r[o].isDataTexture?s.push(ih(r[o].image)):s.push(ih(r[o]))}else s=ih(r);i.url=s}return t||(e.images[this.uuid]=i),i}};function ih(n){return typeof HTMLImageElement<"u"&&n instanceof HTMLImageElement||typeof HTMLCanvasElement<"u"&&n instanceof HTMLCanvasElement||typeof ImageBitmap<"u"&&n instanceof ImageBitmap?Dc.getDataURL(n):n.data?{data:Array.from(n.data),width:n.width,height:n.height,type:n.data.constructor.name}:(console.warn("THREE.Texture: Unable to serialize Texture."),{})}var Dx=0,rh=new D,vn=class n extends li{constructor(e=n.DEFAULT_IMAGE,t=n.DEFAULT_MAPPING,i=tr,r=tr,s=Qn,o=cr,a=Vn,c=gi,l=n.DEFAULT_ANISOTROPY,u=ki){super(),this.isTexture=!0,Object.defineProperty(this,"id",{value:Dx++}),this.uuid=Ii(),this.name="",this.source=new Ds(e),this.mipmaps=[],this.mapping=t,this.channel=0,this.wrapS=i,this.wrapT=r,this.magFilter=s,this.minFilter=o,this.anisotropy=l,this.format=a,this.internalFormat=null,this.type=c,this.offset=new Re(0,0),this.repeat=new Re(1,1),this.center=new Re(0,0),this.rotation=0,this.matrixAutoUpdate=!0,this.matrix=new ze,this.generateMipmaps=!0,this.premultiplyAlpha=!1,this.flipY=!0,this.unpackAlignment=4,this.colorSpace=u,this.userData={},this.updateRanges=[],this.version=0,this.onUpdate=null,this.renderTarget=null,this.isRenderTargetTexture=!1,this.isArrayTexture=!!(e&&e.depth&&e.depth>1),this.pmremVersion=0}get width(){return this.source.getSize(rh).x}get height(){return this.source.getSize(rh).y}get depth(){return this.source.getSize(rh).z}get image(){return this.source.data}set image(e=null){this.source.data=e}updateMatrix(){this.matrix.setUvTransform(this.offset.x,this.offset.y,this.repeat.x,this.repeat.y,this.rotation,this.center.x,this.center.y)}addUpdateRange(e,t){this.updateRanges.push({start:e,count:t})}clearUpdateRanges(){this.updateRanges.length=0}clone(){return new this.constructor().copy(this)}copy(e){return this.name=e.name,this.source=e.source,this.mipmaps=e.mipmaps.slice(0),this.mapping=e.mapping,this.channel=e.channel,this.wrapS=e.wrapS,this.wrapT=e.wrapT,this.magFilter=e.magFilter,this.minFilter=e.minFilter,this.anisotropy=e.anisotropy,this.format=e.format,this.internalFormat=e.internalFormat,this.type=e.type,this.offset.copy(e.offset),this.repeat.copy(e.repeat),this.center.copy(e.center),this.rotation=e.rotation,this.matrixAutoUpdate=e.matrixAutoUpdate,this.matrix.copy(e.matrix),this.generateMipmaps=e.generateMipmaps,this.premultiplyAlpha=e.premultiplyAlpha,this.flipY=e.flipY,this.unpackAlignment=e.unpackAlignment,this.colorSpace=e.colorSpace,this.renderTarget=e.renderTarget,this.isRenderTargetTexture=e.isRenderTargetTexture,this.isArrayTexture=e.isArrayTexture,this.userData=JSON.parse(JSON.stringify(e.userData)),this.needsUpdate=!0,this}setValues(e){for(let t in e){let i=e[t];if(i===void 0){console.warn(`THREE.Texture.setValues(): parameter '${t}' has value of undefined.`);continue}let r=this[t];if(r===void 0){console.warn(`THREE.Texture.setValues(): property '${t}' does not exist.`);continue}r&&i&&r.isVector2&&i.isVector2||r&&i&&r.isVector3&&i.isVector3||r&&i&&r.isMatrix3&&i.isMatrix3?r.copy(i):this[t]=i}}toJSON(e){let t=e===void 0||typeof e=="string";if(!t&&e.textures[this.uuid]!==void 0)return e.textures[this.uuid];let i={metadata:{version:4.7,type:"Texture",generator:"Texture.toJSON"},uuid:this.uuid,name:this.name,image:this.source.toJSON(e).uuid,mapping:this.mapping,channel:this.channel,repeat:[this.repeat.x,this.repeat.y],offset:[this.offset.x,this.offset.y],center:[this.center.x,this.center.y],rotation:this.rotation,wrap:[this.wrapS,this.wrapT],format:this.format,internalFormat:this.internalFormat,type:this.type,colorSpace:this.colorSpace,minFilter:this.minFilter,magFilter:this.magFilter,anisotropy:this.anisotropy,flipY:this.flipY,generateMipmaps:this.generateMipmaps,premultiplyAlpha:this.premultiplyAlpha,unpackAlignment:this.unpackAlignment};return Object.keys(this.userData).length>0&&(i.userData=this.userData),t||(e.textures[this.uuid]=i),i}dispose(){this.dispatchEvent({type:"dispose"})}transformUv(e){if(this.mapping!==Fh)return e;if(e.applyMatrix3(this.matrix),e.x<0||e.x>1)switch(this.wrapS){case Rc:e.x=e.x-Math.floor(e.x);break;case tr:e.x=e.x<0?0:1;break;case Cc:Math.abs(Math.floor(e.x)%2)===1?e.x=Math.ceil(e.x)-e.x:e.x=e.x-Math.floor(e.x);break}if(e.y<0||e.y>1)switch(this.wrapT){case Rc:e.y=e.y-Math.floor(e.y);break;case tr:e.y=e.y<0?0:1;break;case Cc:Math.abs(Math.floor(e.y)%2)===1?e.y=Math.ceil(e.y)-e.y:e.y=e.y-Math.floor(e.y);break}return this.flipY&&(e.y=1-e.y),e}set needsUpdate(e){e===!0&&(this.version++,this.source.needsUpdate=!0)}set needsPMREMUpdate(e){e===!0&&this.pmremVersion++}};vn.DEFAULT_IMAGE=null;vn.DEFAULT_MAPPING=Fh;vn.DEFAULT_ANISOTROPY=1;var It=class n{constructor(e=0,t=0,i=0,r=1){n.prototype.isVector4=!0,this.x=e,this.y=t,this.z=i,this.w=r}get width(){return this.z}set width(e){this.z=e}get height(){return this.w}set height(e){this.w=e}set(e,t,i,r){return this.x=e,this.y=t,this.z=i,this.w=r,this}setScalar(e){return this.x=e,this.y=e,this.z=e,this.w=e,this}setX(e){return this.x=e,this}setY(e){return this.y=e,this}setZ(e){return this.z=e,this}setW(e){return this.w=e,this}setComponent(e,t){switch(e){case 0:this.x=t;break;case 1:this.y=t;break;case 2:this.z=t;break;case 3:this.w=t;break;default:throw new Error("index is out of range: "+e)}return this}getComponent(e){switch(e){case 0:return this.x;case 1:return this.y;case 2:return this.z;case 3:return this.w;default:throw new Error("index is out of range: "+e)}}clone(){return new this.constructor(this.x,this.y,this.z,this.w)}copy(e){return this.x=e.x,this.y=e.y,this.z=e.z,this.w=e.w!==void 0?e.w:1,this}add(e){return this.x+=e.x,this.y+=e.y,this.z+=e.z,this.w+=e.w,this}addScalar(e){return this.x+=e,this.y+=e,this.z+=e,this.w+=e,this}addVectors(e,t){return this.x=e.x+t.x,this.y=e.y+t.y,this.z=e.z+t.z,this.w=e.w+t.w,this}addScaledVector(e,t){return this.x+=e.x*t,this.y+=e.y*t,this.z+=e.z*t,this.w+=e.w*t,this}sub(e){return this.x-=e.x,this.y-=e.y,this.z-=e.z,this.w-=e.w,this}subScalar(e){return this.x-=e,this.y-=e,this.z-=e,this.w-=e,this}subVectors(e,t){return this.x=e.x-t.x,this.y=e.y-t.y,this.z=e.z-t.z,this.w=e.w-t.w,this}multiply(e){return this.x*=e.x,this.y*=e.y,this.z*=e.z,this.w*=e.w,this}multiplyScalar(e){return this.x*=e,this.y*=e,this.z*=e,this.w*=e,this}applyMatrix4(e){let t=this.x,i=this.y,r=this.z,s=this.w,o=e.elements;return this.x=o[0]*t+o[4]*i+o[8]*r+o[12]*s,this.y=o[1]*t+o[5]*i+o[9]*r+o[13]*s,this.z=o[2]*t+o[6]*i+o[10]*r+o[14]*s,this.w=o[3]*t+o[7]*i+o[11]*r+o[15]*s,this}divide(e){return this.x/=e.x,this.y/=e.y,this.z/=e.z,this.w/=e.w,this}divideScalar(e){return this.multiplyScalar(1/e)}setAxisAngleFromQuaternion(e){this.w=2*Math.acos(e.w);let t=Math.sqrt(1-e.w*e.w);return t<1e-4?(this.x=1,this.y=0,this.z=0):(this.x=e.x/t,this.y=e.y/t,this.z=e.z/t),this}setAxisAngleFromRotationMatrix(e){let t,i,r,s,c=e.elements,l=c[0],u=c[4],d=c[8],f=c[1],p=c[5],_=c[9],g=c[2],m=c[6],h=c[10];if(Math.abs(u-f)<.01&&Math.abs(d-g)<.01&&Math.abs(_-m)<.01){if(Math.abs(u+f)<.1&&Math.abs(d+g)<.1&&Math.abs(_+m)<.1&&Math.abs(l+p+h-3)<.1)return this.set(1,0,0,0),this;t=Math.PI;let x=(l+1)/2,v=(p+1)/2,w=(h+1)/2,A=(u+f)/4,C=(d+g)/4,N=(_+m)/4;return x>v&&x>w?x<.01?(i=0,r=.707106781,s=.707106781):(i=Math.sqrt(x),r=A/i,s=C/i):v>w?v<.01?(i=.707106781,r=0,s=.707106781):(r=Math.sqrt(v),i=A/r,s=N/r):w<.01?(i=.707106781,r=.707106781,s=0):(s=Math.sqrt(w),i=C/s,r=N/s),this.set(i,r,s,t),this}let y=Math.sqrt((m-_)*(m-_)+(d-g)*(d-g)+(f-u)*(f-u));return Math.abs(y)<.001&&(y=1),this.x=(m-_)/y,this.y=(d-g)/y,this.z=(f-u)/y,this.w=Math.acos((l+p+h-1)/2),this}setFromMatrixPosition(e){let t=e.elements;return this.x=t[12],this.y=t[13],this.z=t[14],this.w=t[15],this}min(e){return this.x=Math.min(this.x,e.x),this.y=Math.min(this.y,e.y),this.z=Math.min(this.z,e.z),this.w=Math.min(this.w,e.w),this}max(e){return this.x=Math.max(this.x,e.x),this.y=Math.max(this.y,e.y),this.z=Math.max(this.z,e.z),this.w=Math.max(this.w,e.w),this}clamp(e,t){return this.x=je(this.x,e.x,t.x),this.y=je(this.y,e.y,t.y),this.z=je(this.z,e.z,t.z),this.w=je(this.w,e.w,t.w),this}clampScalar(e,t){return this.x=je(this.x,e,t),this.y=je(this.y,e,t),this.z=je(this.z,e,t),this.w=je(this.w,e,t),this}clampLength(e,t){let i=this.length();return this.divideScalar(i||1).multiplyScalar(je(i,e,t))}floor(){return this.x=Math.floor(this.x),this.y=Math.floor(this.y),this.z=Math.floor(this.z),this.w=Math.floor(this.w),this}ceil(){return this.x=Math.ceil(this.x),this.y=Math.ceil(this.y),this.z=Math.ceil(this.z),this.w=Math.ceil(this.w),this}round(){return this.x=Math.round(this.x),this.y=Math.round(this.y),this.z=Math.round(this.z),this.w=Math.round(this.w),this}roundToZero(){return this.x=Math.trunc(this.x),this.y=Math.trunc(this.y),this.z=Math.trunc(this.z),this.w=Math.trunc(this.w),this}negate(){return this.x=-this.x,this.y=-this.y,this.z=-this.z,this.w=-this.w,this}dot(e){return this.x*e.x+this.y*e.y+this.z*e.z+this.w*e.w}lengthSq(){return this.x*this.x+this.y*this.y+this.z*this.z+this.w*this.w}length(){return Math.sqrt(this.x*this.x+this.y*this.y+this.z*this.z+this.w*this.w)}manhattanLength(){return Math.abs(this.x)+Math.abs(this.y)+Math.abs(this.z)+Math.abs(this.w)}normalize(){return this.divideScalar(this.length()||1)}setLength(e){return this.normalize().multiplyScalar(e)}lerp(e,t){return this.x+=(e.x-this.x)*t,this.y+=(e.y-this.y)*t,this.z+=(e.z-this.z)*t,this.w+=(e.w-this.w)*t,this}lerpVectors(e,t,i){return this.x=e.x+(t.x-e.x)*i,this.y=e.y+(t.y-e.y)*i,this.z=e.z+(t.z-e.z)*i,this.w=e.w+(t.w-e.w)*i,this}equals(e){return e.x===this.x&&e.y===this.y&&e.z===this.z&&e.w===this.w}fromArray(e,t=0){return this.x=e[t],this.y=e[t+1],this.z=e[t+2],this.w=e[t+3],this}toArray(e=[],t=0){return e[t]=this.x,e[t+1]=this.y,e[t+2]=this.z,e[t+3]=this.w,e}fromBufferAttribute(e,t){return this.x=e.getX(t),this.y=e.getY(t),this.z=e.getZ(t),this.w=e.getW(t),this}random(){return this.x=Math.random(),this.y=Math.random(),this.z=Math.random(),this.w=Math.random(),this}*[Symbol.iterator](){yield this.x,yield this.y,yield this.z,yield this.w}},Nc=class extends li{constructor(e=1,t=1,i={}){super(),i=Object.assign({generateMipmaps:!1,internalFormat:null,minFilter:Qn,depthBuffer:!0,stencilBuffer:!1,resolveDepthBuffer:!0,resolveStencilBuffer:!0,depthTexture:null,samples:0,count:1,depth:1,multiview:!1},i),this.isRenderTarget=!0,this.width=e,this.height=t,this.depth=i.depth,this.scissor=new It(0,0,e,t),this.scissorTest=!1,this.viewport=new It(0,0,e,t);let r={width:e,height:t,depth:i.depth},s=new vn(r);this.textures=[];let o=i.count;for(let a=0;a<o;a++)this.textures[a]=s.clone(),this.textures[a].isRenderTargetTexture=!0,this.textures[a].renderTarget=this;this._setTextureOptions(i),this.depthBuffer=i.depthBuffer,this.stencilBuffer=i.stencilBuffer,this.resolveDepthBuffer=i.resolveDepthBuffer,this.resolveStencilBuffer=i.resolveStencilBuffer,this._depthTexture=null,this.depthTexture=i.depthTexture,this.samples=i.samples,this.multiview=i.multiview}_setTextureOptions(e={}){let t={minFilter:Qn,generateMipmaps:!1,flipY:!1,internalFormat:null};e.mapping!==void 0&&(t.mapping=e.mapping),e.wrapS!==void 0&&(t.wrapS=e.wrapS),e.wrapT!==void 0&&(t.wrapT=e.wrapT),e.wrapR!==void 0&&(t.wrapR=e.wrapR),e.magFilter!==void 0&&(t.magFilter=e.magFilter),e.minFilter!==void 0&&(t.minFilter=e.minFilter),e.format!==void 0&&(t.format=e.format),e.type!==void 0&&(t.type=e.type),e.anisotropy!==void 0&&(t.anisotropy=e.anisotropy),e.colorSpace!==void 0&&(t.colorSpace=e.colorSpace),e.flipY!==void 0&&(t.flipY=e.flipY),e.generateMipmaps!==void 0&&(t.generateMipmaps=e.generateMipmaps),e.internalFormat!==void 0&&(t.internalFormat=e.internalFormat);for(let i=0;i<this.textures.length;i++)this.textures[i].setValues(t)}get texture(){return this.textures[0]}set texture(e){this.textures[0]=e}set depthTexture(e){this._depthTexture!==null&&(this._depthTexture.renderTarget=null),e!==null&&(e.renderTarget=this),this._depthTexture=e}get depthTexture(){return this._depthTexture}setSize(e,t,i=1){if(this.width!==e||this.height!==t||this.depth!==i){this.width=e,this.height=t,this.depth=i;for(let r=0,s=this.textures.length;r<s;r++)this.textures[r].image.width=e,this.textures[r].image.height=t,this.textures[r].image.depth=i,this.textures[r].isArrayTexture=this.textures[r].image.depth>1;this.dispose()}this.viewport.set(0,0,e,t),this.scissor.set(0,0,e,t)}clone(){return new this.constructor().copy(this)}copy(e){this.width=e.width,this.height=e.height,this.depth=e.depth,this.scissor.copy(e.scissor),this.scissorTest=e.scissorTest,this.viewport.copy(e.viewport),this.textures.length=0;for(let t=0,i=e.textures.length;t<i;t++){this.textures[t]=e.textures[t].clone(),this.textures[t].isRenderTargetTexture=!0,this.textures[t].renderTarget=this;let r=Object.assign({},e.textures[t].image);this.textures[t].source=new Ds(r)}return this.depthBuffer=e.depthBuffer,this.stencilBuffer=e.stencilBuffer,this.resolveDepthBuffer=e.resolveDepthBuffer,this.resolveStencilBuffer=e.resolveStencilBuffer,e.depthTexture!==null&&(this.depthTexture=e.depthTexture.clone()),this.samples=e.samples,this}dispose(){this.dispatchEvent({type:"dispose"})}},ui=class extends Nc{constructor(e=1,t=1,i={}){super(e,t,i),this.isWebGLRenderTarget=!0}},Do=class extends vn{constructor(e=null,t=1,i=1,r=1){super(null),this.isDataArrayTexture=!0,this.image={data:e,width:t,height:i,depth:r},this.magFilter=_n,this.minFilter=_n,this.wrapR=tr,this.generateMipmaps=!1,this.flipY=!1,this.unpackAlignment=1,this.layerUpdates=new Set}addLayerUpdate(e){this.layerUpdates.add(e)}clearLayerUpdates(){this.layerUpdates.clear()}};var Lc=class extends vn{constructor(e=null,t=1,i=1,r=1){super(null),this.isData3DTexture=!0,this.image={data:e,width:t,height:i,depth:r},this.magFilter=_n,this.minFilter=_n,this.wrapR=tr,this.generateMipmaps=!1,this.flipY=!1,this.unpackAlignment=1}};var hi=class{constructor(e=new D(1/0,1/0,1/0),t=new D(-1/0,-1/0,-1/0)){this.isBox3=!0,this.min=e,this.max=t}set(e,t){return this.min.copy(e),this.max.copy(t),this}setFromArray(e){this.makeEmpty();for(let t=0,i=e.length;t<i;t+=3)this.expandByPoint(jn.fromArray(e,t));return this}setFromBufferAttribute(e){this.makeEmpty();for(let t=0,i=e.count;t<i;t++)this.expandByPoint(jn.fromBufferAttribute(e,t));return this}setFromPoints(e){this.makeEmpty();for(let t=0,i=e.length;t<i;t++)this.expandByPoint(e[t]);return this}setFromCenterAndSize(e,t){let i=jn.copy(t).multiplyScalar(.5);return this.min.copy(e).sub(i),this.max.copy(e).add(i),this}setFromObject(e,t=!1){return this.makeEmpty(),this.expandByObject(e,t)}clone(){return new this.constructor().copy(this)}copy(e){return this.min.copy(e.min),this.max.copy(e.max),this}makeEmpty(){return this.min.x=this.min.y=this.min.z=1/0,this.max.x=this.max.y=this.max.z=-1/0,this}isEmpty(){return this.max.x<this.min.x||this.max.y<this.min.y||this.max.z<this.min.z}getCenter(e){return this.isEmpty()?e.set(0,0,0):e.addVectors(this.min,this.max).multiplyScalar(.5)}getSize(e){return this.isEmpty()?e.set(0,0,0):e.subVectors(this.max,this.min)}expandByPoint(e){return this.min.min(e),this.max.max(e),this}expandByVector(e){return this.min.sub(e),this.max.add(e),this}expandByScalar(e){return this.min.addScalar(-e),this.max.addScalar(e),this}expandByObject(e,t=!1){e.updateWorldMatrix(!1,!1);let i=e.geometry;if(i!==void 0){let s=i.getAttribute("position");if(t===!0&&s!==void 0&&e.isInstancedMesh!==!0)for(let o=0,a=s.count;o<a;o++)e.isMesh===!0?e.getVertexPosition(o,jn):jn.fromBufferAttribute(s,o),jn.applyMatrix4(e.matrixWorld),this.expandByPoint(jn);else e.boundingBox!==void 0?(e.boundingBox===null&&e.computeBoundingBox(),Qa.copy(e.boundingBox)):(i.boundingBox===null&&i.computeBoundingBox(),Qa.copy(i.boundingBox)),Qa.applyMatrix4(e.matrixWorld),this.union(Qa)}let r=e.children;for(let s=0,o=r.length;s<o;s++)this.expandByObject(r[s],t);return this}containsPoint(e){return e.x>=this.min.x&&e.x<=this.max.x&&e.y>=this.min.y&&e.y<=this.max.y&&e.z>=this.min.z&&e.z<=this.max.z}containsBox(e){return this.min.x<=e.min.x&&e.max.x<=this.max.x&&this.min.y<=e.min.y&&e.max.y<=this.max.y&&this.min.z<=e.min.z&&e.max.z<=this.max.z}getParameter(e,t){return t.set((e.x-this.min.x)/(this.max.x-this.min.x),(e.y-this.min.y)/(this.max.y-this.min.y),(e.z-this.min.z)/(this.max.z-this.min.z))}intersectsBox(e){return e.max.x>=this.min.x&&e.min.x<=this.max.x&&e.max.y>=this.min.y&&e.min.y<=this.max.y&&e.max.z>=this.min.z&&e.min.z<=this.max.z}intersectsSphere(e){return this.clampPoint(e.center,jn),jn.distanceToSquared(e.center)<=e.radius*e.radius}intersectsPlane(e){let t,i;return e.normal.x>0?(t=e.normal.x*this.min.x,i=e.normal.x*this.max.x):(t=e.normal.x*this.max.x,i=e.normal.x*this.min.x),e.normal.y>0?(t+=e.normal.y*this.min.y,i+=e.normal.y*this.max.y):(t+=e.normal.y*this.max.y,i+=e.normal.y*this.min.y),e.normal.z>0?(t+=e.normal.z*this.min.z,i+=e.normal.z*this.max.z):(t+=e.normal.z*this.max.z,i+=e.normal.z*this.min.z),t<=-e.constant&&i>=-e.constant}intersectsTriangle(e){if(this.isEmpty())return!1;this.getCenter(go),ec.subVectors(this.max,go),ds.subVectors(e.a,go),fs.subVectors(e.b,go),ps.subVectors(e.c,go),Yi.subVectors(fs,ds),Zi.subVectors(ps,fs),Rr.subVectors(ds,ps);let t=[0,-Yi.z,Yi.y,0,-Zi.z,Zi.y,0,-Rr.z,Rr.y,Yi.z,0,-Yi.x,Zi.z,0,-Zi.x,Rr.z,0,-Rr.x,-Yi.y,Yi.x,0,-Zi.y,Zi.x,0,-Rr.y,Rr.x,0];return!sh(t,ds,fs,ps,ec)||(t=[1,0,0,0,1,0,0,0,1],!sh(t,ds,fs,ps,ec))?!1:(tc.crossVectors(Yi,Zi),t=[tc.x,tc.y,tc.z],sh(t,ds,fs,ps,ec))}clampPoint(e,t){return t.copy(e).clamp(this.min,this.max)}distanceToPoint(e){return this.clampPoint(e,jn).distanceTo(e)}getBoundingSphere(e){return this.isEmpty()?e.makeEmpty():(this.getCenter(e.center),e.radius=this.getSize(jn).length()*.5),e}intersect(e){return this.min.max(e.min),this.max.min(e.max),this.isEmpty()&&this.makeEmpty(),this}union(e){return this.min.min(e.min),this.max.max(e.max),this}applyMatrix4(e){return this.isEmpty()?this:(Ei[0].set(this.min.x,this.min.y,this.min.z).applyMatrix4(e),Ei[1].set(this.min.x,this.min.y,this.max.z).applyMatrix4(e),Ei[2].set(this.min.x,this.max.y,this.min.z).applyMatrix4(e),Ei[3].set(this.min.x,this.max.y,this.max.z).applyMatrix4(e),Ei[4].set(this.max.x,this.min.y,this.min.z).applyMatrix4(e),Ei[5].set(this.max.x,this.min.y,this.max.z).applyMatrix4(e),Ei[6].set(this.max.x,this.max.y,this.min.z).applyMatrix4(e),Ei[7].set(this.max.x,this.max.y,this.max.z).applyMatrix4(e),this.setFromPoints(Ei),this)}translate(e){return this.min.add(e),this.max.add(e),this}equals(e){return e.min.equals(this.min)&&e.max.equals(this.max)}toJSON(){return{min:this.min.toArray(),max:this.max.toArray()}}fromJSON(e){return this.min.fromArray(e.min),this.max.fromArray(e.max),this}},Ei=[new D,new D,new D,new D,new D,new D,new D,new D],jn=new D,Qa=new hi,ds=new D,fs=new D,ps=new D,Yi=new D,Zi=new D,Rr=new D,go=new D,ec=new D,tc=new D,Cr=new D;function sh(n,e,t,i,r){for(let s=0,o=n.length-3;s<=o;s+=3){Cr.fromArray(n,s);let a=r.x*Math.abs(Cr.x)+r.y*Math.abs(Cr.y)+r.z*Math.abs(Cr.z),c=e.dot(Cr),l=t.dot(Cr),u=i.dot(Cr);if(Math.max(-Math.max(c,l,u),Math.min(c,l,u))>a)return!1}return!0}var Nx=new hi,_o=new D,oh=new D,di=class{constructor(e=new D,t=-1){this.isSphere=!0,this.center=e,this.radius=t}set(e,t){return this.center.copy(e),this.radius=t,this}setFromPoints(e,t){let i=this.center;t!==void 0?i.copy(t):Nx.setFromPoints(e).getCenter(i);let r=0;for(let s=0,o=e.length;s<o;s++)r=Math.max(r,i.distanceToSquared(e[s]));return this.radius=Math.sqrt(r),this}copy(e){return this.center.copy(e.center),this.radius=e.radius,this}isEmpty(){return this.radius<0}makeEmpty(){return this.center.set(0,0,0),this.radius=-1,this}containsPoint(e){return e.distanceToSquared(this.center)<=this.radius*this.radius}distanceToPoint(e){return e.distanceTo(this.center)-this.radius}intersectsSphere(e){let t=this.radius+e.radius;return e.center.distanceToSquared(this.center)<=t*t}intersectsBox(e){return e.intersectsSphere(this)}intersectsPlane(e){return Math.abs(e.distanceToPoint(this.center))<=this.radius}clampPoint(e,t){let i=this.center.distanceToSquared(e);return t.copy(e),i>this.radius*this.radius&&(t.sub(this.center).normalize(),t.multiplyScalar(this.radius).add(this.center)),t}getBoundingBox(e){return this.isEmpty()?(e.makeEmpty(),e):(e.set(this.center,this.center),e.expandByScalar(this.radius),e)}applyMatrix4(e){return this.center.applyMatrix4(e),this.radius=this.radius*e.getMaxScaleOnAxis(),this}translate(e){return this.center.add(e),this}expandByPoint(e){if(this.isEmpty())return this.center.copy(e),this.radius=0,this;_o.subVectors(e,this.center);let t=_o.lengthSq();if(t>this.radius*this.radius){let i=Math.sqrt(t),r=(i-this.radius)*.5;this.center.addScaledVector(_o,r/i),this.radius+=r}return this}union(e){return e.isEmpty()?this:this.isEmpty()?(this.copy(e),this):(this.center.equals(e.center)===!0?this.radius=Math.max(this.radius,e.radius):(oh.subVectors(e.center,this.center).setLength(e.radius),this.expandByPoint(_o.copy(e.center).add(oh)),this.expandByPoint(_o.copy(e.center).sub(oh))),this)}equals(e){return e.center.equals(this.center)&&e.radius===this.radius}clone(){return new this.constructor().copy(this)}toJSON(){return{radius:this.radius,center:this.center.toArray()}}fromJSON(e){return this.radius=e.radius,this.center.fromArray(e.center),this}},wi=new D,ah=new D,nc=new D,Ki=new D,ch=new D,ic=new D,lh=new D,Li=class{constructor(e=new D,t=new D(0,0,-1)){this.origin=e,this.direction=t}set(e,t){return this.origin.copy(e),this.direction.copy(t),this}copy(e){return this.origin.copy(e.origin),this.direction.copy(e.direction),this}at(e,t){return t.copy(this.origin).addScaledVector(this.direction,e)}lookAt(e){return this.direction.copy(e).sub(this.origin).normalize(),this}recast(e){return this.origin.copy(this.at(e,wi)),this}closestPointToPoint(e,t){t.subVectors(e,this.origin);let i=t.dot(this.direction);return i<0?t.copy(this.origin):t.copy(this.origin).addScaledVector(this.direction,i)}distanceToPoint(e){return Math.sqrt(this.distanceSqToPoint(e))}distanceSqToPoint(e){let t=wi.subVectors(e,this.origin).dot(this.direction);return t<0?this.origin.distanceToSquared(e):(wi.copy(this.origin).addScaledVector(this.direction,t),wi.distanceToSquared(e))}distanceSqToSegment(e,t,i,r){ah.copy(e).add(t).multiplyScalar(.5),nc.copy(t).sub(e).normalize(),Ki.copy(this.origin).sub(ah);let s=e.distanceTo(t)*.5,o=-this.direction.dot(nc),a=Ki.dot(this.direction),c=-Ki.dot(nc),l=Ki.lengthSq(),u=Math.abs(1-o*o),d,f,p,_;if(u>0)if(d=o*c-a,f=o*a-c,_=s*u,d>=0)if(f>=-_)if(f<=_){let g=1/u;d*=g,f*=g,p=d*(d+o*f+2*a)+f*(o*d+f+2*c)+l}else f=s,d=Math.max(0,-(o*f+a)),p=-d*d+f*(f+2*c)+l;else f=-s,d=Math.max(0,-(o*f+a)),p=-d*d+f*(f+2*c)+l;else f<=-_?(d=Math.max(0,-(-o*s+a)),f=d>0?-s:Math.min(Math.max(-s,-c),s),p=-d*d+f*(f+2*c)+l):f<=_?(d=0,f=Math.min(Math.max(-s,-c),s),p=f*(f+2*c)+l):(d=Math.max(0,-(o*s+a)),f=d>0?s:Math.min(Math.max(-s,-c),s),p=-d*d+f*(f+2*c)+l);else f=o>0?-s:s,d=Math.max(0,-(o*f+a)),p=-d*d+f*(f+2*c)+l;return i&&i.copy(this.origin).addScaledVector(this.direction,d),r&&r.copy(ah).addScaledVector(nc,f),p}intersectSphere(e,t){wi.subVectors(e.center,this.origin);let i=wi.dot(this.direction),r=wi.dot(wi)-i*i,s=e.radius*e.radius;if(r>s)return null;let o=Math.sqrt(s-r),a=i-o,c=i+o;return c<0?null:a<0?this.at(c,t):this.at(a,t)}intersectsSphere(e){return e.radius<0?!1:this.distanceSqToPoint(e.center)<=e.radius*e.radius}distanceToPlane(e){let t=e.normal.dot(this.direction);if(t===0)return e.distanceToPoint(this.origin)===0?0:null;let i=-(this.origin.dot(e.normal)+e.constant)/t;return i>=0?i:null}intersectPlane(e,t){let i=this.distanceToPlane(e);return i===null?null:this.at(i,t)}intersectsPlane(e){let t=e.distanceToPoint(this.origin);return t===0||e.normal.dot(this.direction)*t<0}intersectBox(e,t){let i,r,s,o,a,c,l=1/this.direction.x,u=1/this.direction.y,d=1/this.direction.z,f=this.origin;return l>=0?(i=(e.min.x-f.x)*l,r=(e.max.x-f.x)*l):(i=(e.max.x-f.x)*l,r=(e.min.x-f.x)*l),u>=0?(s=(e.min.y-f.y)*u,o=(e.max.y-f.y)*u):(s=(e.max.y-f.y)*u,o=(e.min.y-f.y)*u),i>o||s>r||((s>i||isNaN(i))&&(i=s),(o<r||isNaN(r))&&(r=o),d>=0?(a=(e.min.z-f.z)*d,c=(e.max.z-f.z)*d):(a=(e.max.z-f.z)*d,c=(e.min.z-f.z)*d),i>c||a>r)||((a>i||i!==i)&&(i=a),(c<r||r!==r)&&(r=c),r<0)?null:this.at(i>=0?i:r,t)}intersectsBox(e){return this.intersectBox(e,wi)!==null}intersectTriangle(e,t,i,r,s){ch.subVectors(t,e),ic.subVectors(i,e),lh.crossVectors(ch,ic);let o=this.direction.dot(lh),a;if(o>0){if(r)return null;a=1}else if(o<0)a=-1,o=-o;else return null;Ki.subVectors(this.origin,e);let c=a*this.direction.dot(ic.crossVectors(Ki,ic));if(c<0)return null;let l=a*this.direction.dot(ch.cross(Ki));if(l<0||c+l>o)return null;let u=-a*Ki.dot(lh);return u<0?null:this.at(u/o,s)}applyMatrix4(e){return this.origin.applyMatrix4(e),this.direction.transformDirection(e),this}equals(e){return e.origin.equals(this.origin)&&e.direction.equals(this.direction)}clone(){return new this.constructor().copy(this)}},dt=class n{constructor(e,t,i,r,s,o,a,c,l,u,d,f,p,_,g,m){n.prototype.isMatrix4=!0,this.elements=[1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1],e!==void 0&&this.set(e,t,i,r,s,o,a,c,l,u,d,f,p,_,g,m)}set(e,t,i,r,s,o,a,c,l,u,d,f,p,_,g,m){let h=this.elements;return h[0]=e,h[4]=t,h[8]=i,h[12]=r,h[1]=s,h[5]=o,h[9]=a,h[13]=c,h[2]=l,h[6]=u,h[10]=d,h[14]=f,h[3]=p,h[7]=_,h[11]=g,h[15]=m,this}identity(){return this.set(1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1),this}clone(){return new n().fromArray(this.elements)}copy(e){let t=this.elements,i=e.elements;return t[0]=i[0],t[1]=i[1],t[2]=i[2],t[3]=i[3],t[4]=i[4],t[5]=i[5],t[6]=i[6],t[7]=i[7],t[8]=i[8],t[9]=i[9],t[10]=i[10],t[11]=i[11],t[12]=i[12],t[13]=i[13],t[14]=i[14],t[15]=i[15],this}copyPosition(e){let t=this.elements,i=e.elements;return t[12]=i[12],t[13]=i[13],t[14]=i[14],this}setFromMatrix3(e){let t=e.elements;return this.set(t[0],t[3],t[6],0,t[1],t[4],t[7],0,t[2],t[5],t[8],0,0,0,0,1),this}extractBasis(e,t,i){return e.setFromMatrixColumn(this,0),t.setFromMatrixColumn(this,1),i.setFromMatrixColumn(this,2),this}makeBasis(e,t,i){return this.set(e.x,t.x,i.x,0,e.y,t.y,i.y,0,e.z,t.z,i.z,0,0,0,0,1),this}extractRotation(e){let t=this.elements,i=e.elements,r=1/ms.setFromMatrixColumn(e,0).length(),s=1/ms.setFromMatrixColumn(e,1).length(),o=1/ms.setFromMatrixColumn(e,2).length();return t[0]=i[0]*r,t[1]=i[1]*r,t[2]=i[2]*r,t[3]=0,t[4]=i[4]*s,t[5]=i[5]*s,t[6]=i[6]*s,t[7]=0,t[8]=i[8]*o,t[9]=i[9]*o,t[10]=i[10]*o,t[11]=0,t[12]=0,t[13]=0,t[14]=0,t[15]=1,this}makeRotationFromEuler(e){let t=this.elements,i=e.x,r=e.y,s=e.z,o=Math.cos(i),a=Math.sin(i),c=Math.cos(r),l=Math.sin(r),u=Math.cos(s),d=Math.sin(s);if(e.order==="XYZ"){let f=o*u,p=o*d,_=a*u,g=a*d;t[0]=c*u,t[4]=-c*d,t[8]=l,t[1]=p+_*l,t[5]=f-g*l,t[9]=-a*c,t[2]=g-f*l,t[6]=_+p*l,t[10]=o*c}else if(e.order==="YXZ"){let f=c*u,p=c*d,_=l*u,g=l*d;t[0]=f+g*a,t[4]=_*a-p,t[8]=o*l,t[1]=o*d,t[5]=o*u,t[9]=-a,t[2]=p*a-_,t[6]=g+f*a,t[10]=o*c}else if(e.order==="ZXY"){let f=c*u,p=c*d,_=l*u,g=l*d;t[0]=f-g*a,t[4]=-o*d,t[8]=_+p*a,t[1]=p+_*a,t[5]=o*u,t[9]=g-f*a,t[2]=-o*l,t[6]=a,t[10]=o*c}else if(e.order==="ZYX"){let f=o*u,p=o*d,_=a*u,g=a*d;t[0]=c*u,t[4]=_*l-p,t[8]=f*l+g,t[1]=c*d,t[5]=g*l+f,t[9]=p*l-_,t[2]=-l,t[6]=a*c,t[10]=o*c}else if(e.order==="YZX"){let f=o*c,p=o*l,_=a*c,g=a*l;t[0]=c*u,t[4]=g-f*d,t[8]=_*d+p,t[1]=d,t[5]=o*u,t[9]=-a*u,t[2]=-l*u,t[6]=p*d+_,t[10]=f-g*d}else if(e.order==="XZY"){let f=o*c,p=o*l,_=a*c,g=a*l;t[0]=c*u,t[4]=-d,t[8]=l*u,t[1]=f*d+g,t[5]=o*u,t[9]=p*d-_,t[2]=_*d-p,t[6]=a*u,t[10]=g*d+f}return t[3]=0,t[7]=0,t[11]=0,t[12]=0,t[13]=0,t[14]=0,t[15]=1,this}makeRotationFromQuaternion(e){return this.compose(Lx,e,Ux)}lookAt(e,t,i){let r=this.elements;return In.subVectors(e,t),In.lengthSq()===0&&(In.z=1),In.normalize(),Ji.crossVectors(i,In),Ji.lengthSq()===0&&(Math.abs(i.z)===1?In.x+=1e-4:In.z+=1e-4,In.normalize(),Ji.crossVectors(i,In)),Ji.normalize(),rc.crossVectors(In,Ji),r[0]=Ji.x,r[4]=rc.x,r[8]=In.x,r[1]=Ji.y,r[5]=rc.y,r[9]=In.y,r[2]=Ji.z,r[6]=rc.z,r[10]=In.z,this}multiply(e){return this.multiplyMatrices(this,e)}premultiply(e){return this.multiplyMatrices(e,this)}multiplyMatrices(e,t){let i=e.elements,r=t.elements,s=this.elements,o=i[0],a=i[4],c=i[8],l=i[12],u=i[1],d=i[5],f=i[9],p=i[13],_=i[2],g=i[6],m=i[10],h=i[14],y=i[3],x=i[7],v=i[11],w=i[15],A=r[0],C=r[4],N=r[8],S=r[12],E=r[1],P=r[5],F=r[9],z=r[13],G=r[2],j=r[6],W=r[10],ie=r[14],V=r[3],ae=r[7],he=r[11],Te=r[15];return s[0]=o*A+a*E+c*G+l*V,s[4]=o*C+a*P+c*j+l*ae,s[8]=o*N+a*F+c*W+l*he,s[12]=o*S+a*z+c*ie+l*Te,s[1]=u*A+d*E+f*G+p*V,s[5]=u*C+d*P+f*j+p*ae,s[9]=u*N+d*F+f*W+p*he,s[13]=u*S+d*z+f*ie+p*Te,s[2]=_*A+g*E+m*G+h*V,s[6]=_*C+g*P+m*j+h*ae,s[10]=_*N+g*F+m*W+h*he,s[14]=_*S+g*z+m*ie+h*Te,s[3]=y*A+x*E+v*G+w*V,s[7]=y*C+x*P+v*j+w*ae,s[11]=y*N+x*F+v*W+w*he,s[15]=y*S+x*z+v*ie+w*Te,this}multiplyScalar(e){let t=this.elements;return t[0]*=e,t[4]*=e,t[8]*=e,t[12]*=e,t[1]*=e,t[5]*=e,t[9]*=e,t[13]*=e,t[2]*=e,t[6]*=e,t[10]*=e,t[14]*=e,t[3]*=e,t[7]*=e,t[11]*=e,t[15]*=e,this}determinant(){let e=this.elements,t=e[0],i=e[4],r=e[8],s=e[12],o=e[1],a=e[5],c=e[9],l=e[13],u=e[2],d=e[6],f=e[10],p=e[14],_=e[3],g=e[7],m=e[11],h=e[15];return _*(+s*c*d-r*l*d-s*a*f+i*l*f+r*a*p-i*c*p)+g*(+t*c*p-t*l*f+s*o*f-r*o*p+r*l*u-s*c*u)+m*(+t*l*d-t*a*p-s*o*d+i*o*p+s*a*u-i*l*u)+h*(-r*a*u-t*c*d+t*a*f+r*o*d-i*o*f+i*c*u)}transpose(){let e=this.elements,t;return t=e[1],e[1]=e[4],e[4]=t,t=e[2],e[2]=e[8],e[8]=t,t=e[6],e[6]=e[9],e[9]=t,t=e[3],e[3]=e[12],e[12]=t,t=e[7],e[7]=e[13],e[13]=t,t=e[11],e[11]=e[14],e[14]=t,this}setPosition(e,t,i){let r=this.elements;return e.isVector3?(r[12]=e.x,r[13]=e.y,r[14]=e.z):(r[12]=e,r[13]=t,r[14]=i),this}invert(){let e=this.elements,t=e[0],i=e[1],r=e[2],s=e[3],o=e[4],a=e[5],c=e[6],l=e[7],u=e[8],d=e[9],f=e[10],p=e[11],_=e[12],g=e[13],m=e[14],h=e[15],y=d*m*l-g*f*l+g*c*p-a*m*p-d*c*h+a*f*h,x=_*f*l-u*m*l-_*c*p+o*m*p+u*c*h-o*f*h,v=u*g*l-_*d*l+_*a*p-o*g*p-u*a*h+o*d*h,w=_*d*c-u*g*c-_*a*f+o*g*f+u*a*m-o*d*m,A=t*y+i*x+r*v+s*w;if(A===0)return this.set(0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0);let C=1/A;return e[0]=y*C,e[1]=(g*f*s-d*m*s-g*r*p+i*m*p+d*r*h-i*f*h)*C,e[2]=(a*m*s-g*c*s+g*r*l-i*m*l-a*r*h+i*c*h)*C,e[3]=(d*c*s-a*f*s-d*r*l+i*f*l+a*r*p-i*c*p)*C,e[4]=x*C,e[5]=(u*m*s-_*f*s+_*r*p-t*m*p-u*r*h+t*f*h)*C,e[6]=(_*c*s-o*m*s-_*r*l+t*m*l+o*r*h-t*c*h)*C,e[7]=(o*f*s-u*c*s+u*r*l-t*f*l-o*r*p+t*c*p)*C,e[8]=v*C,e[9]=(_*d*s-u*g*s-_*i*p+t*g*p+u*i*h-t*d*h)*C,e[10]=(o*g*s-_*a*s+_*i*l-t*g*l-o*i*h+t*a*h)*C,e[11]=(u*a*s-o*d*s-u*i*l+t*d*l+o*i*p-t*a*p)*C,e[12]=w*C,e[13]=(u*g*r-_*d*r+_*i*f-t*g*f-u*i*m+t*d*m)*C,e[14]=(_*a*r-o*g*r-_*i*c+t*g*c+o*i*m-t*a*m)*C,e[15]=(o*d*r-u*a*r+u*i*c-t*d*c-o*i*f+t*a*f)*C,this}scale(e){let t=this.elements,i=e.x,r=e.y,s=e.z;return t[0]*=i,t[4]*=r,t[8]*=s,t[1]*=i,t[5]*=r,t[9]*=s,t[2]*=i,t[6]*=r,t[10]*=s,t[3]*=i,t[7]*=r,t[11]*=s,this}getMaxScaleOnAxis(){let e=this.elements,t=e[0]*e[0]+e[1]*e[1]+e[2]*e[2],i=e[4]*e[4]+e[5]*e[5]+e[6]*e[6],r=e[8]*e[8]+e[9]*e[9]+e[10]*e[10];return Math.sqrt(Math.max(t,i,r))}makeTranslation(e,t,i){return e.isVector3?this.set(1,0,0,e.x,0,1,0,e.y,0,0,1,e.z,0,0,0,1):this.set(1,0,0,e,0,1,0,t,0,0,1,i,0,0,0,1),this}makeRotationX(e){let t=Math.cos(e),i=Math.sin(e);return this.set(1,0,0,0,0,t,-i,0,0,i,t,0,0,0,0,1),this}makeRotationY(e){let t=Math.cos(e),i=Math.sin(e);return this.set(t,0,i,0,0,1,0,0,-i,0,t,0,0,0,0,1),this}makeRotationZ(e){let t=Math.cos(e),i=Math.sin(e);return this.set(t,-i,0,0,i,t,0,0,0,0,1,0,0,0,0,1),this}makeRotationAxis(e,t){let i=Math.cos(t),r=Math.sin(t),s=1-i,o=e.x,a=e.y,c=e.z,l=s*o,u=s*a;return this.set(l*o+i,l*a-r*c,l*c+r*a,0,l*a+r*c,u*a+i,u*c-r*o,0,l*c-r*a,u*c+r*o,s*c*c+i,0,0,0,0,1),this}makeScale(e,t,i){return this.set(e,0,0,0,0,t,0,0,0,0,i,0,0,0,0,1),this}makeShear(e,t,i,r,s,o){return this.set(1,i,s,0,e,1,o,0,t,r,1,0,0,0,0,1),this}compose(e,t,i){let r=this.elements,s=t._x,o=t._y,a=t._z,c=t._w,l=s+s,u=o+o,d=a+a,f=s*l,p=s*u,_=s*d,g=o*u,m=o*d,h=a*d,y=c*l,x=c*u,v=c*d,w=i.x,A=i.y,C=i.z;return r[0]=(1-(g+h))*w,r[1]=(p+v)*w,r[2]=(_-x)*w,r[3]=0,r[4]=(p-v)*A,r[5]=(1-(f+h))*A,r[6]=(m+y)*A,r[7]=0,r[8]=(_+x)*C,r[9]=(m-y)*C,r[10]=(1-(f+g))*C,r[11]=0,r[12]=e.x,r[13]=e.y,r[14]=e.z,r[15]=1,this}decompose(e,t,i){let r=this.elements,s=ms.set(r[0],r[1],r[2]).length(),o=ms.set(r[4],r[5],r[6]).length(),a=ms.set(r[8],r[9],r[10]).length();this.determinant()<0&&(s=-s),e.x=r[12],e.y=r[13],e.z=r[14],Yn.copy(this);let l=1/s,u=1/o,d=1/a;return Yn.elements[0]*=l,Yn.elements[1]*=l,Yn.elements[2]*=l,Yn.elements[4]*=u,Yn.elements[5]*=u,Yn.elements[6]*=u,Yn.elements[8]*=d,Yn.elements[9]*=d,Yn.elements[10]*=d,t.setFromRotationMatrix(Yn),i.x=s,i.y=o,i.z=a,this}makePerspective(e,t,i,r,s,o,a=Jn,c=!1){let l=this.elements,u=2*s/(t-e),d=2*s/(i-r),f=(t+e)/(t-e),p=(i+r)/(i-r),_,g;if(c)_=s/(o-s),g=o*s/(o-s);else if(a===Jn)_=-(o+s)/(o-s),g=-2*o*s/(o-s);else if(a===Po)_=-o/(o-s),g=-o*s/(o-s);else throw new Error("THREE.Matrix4.makePerspective(): Invalid coordinate system: "+a);return l[0]=u,l[4]=0,l[8]=f,l[12]=0,l[1]=0,l[5]=d,l[9]=p,l[13]=0,l[2]=0,l[6]=0,l[10]=_,l[14]=g,l[3]=0,l[7]=0,l[11]=-1,l[15]=0,this}makeOrthographic(e,t,i,r,s,o,a=Jn,c=!1){let l=this.elements,u=2/(t-e),d=2/(i-r),f=-(t+e)/(t-e),p=-(i+r)/(i-r),_,g;if(c)_=1/(o-s),g=o/(o-s);else if(a===Jn)_=-2/(o-s),g=-(o+s)/(o-s);else if(a===Po)_=-1/(o-s),g=-s/(o-s);else throw new Error("THREE.Matrix4.makeOrthographic(): Invalid coordinate system: "+a);return l[0]=u,l[4]=0,l[8]=0,l[12]=f,l[1]=0,l[5]=d,l[9]=0,l[13]=p,l[2]=0,l[6]=0,l[10]=_,l[14]=g,l[3]=0,l[7]=0,l[11]=0,l[15]=1,this}equals(e){let t=this.elements,i=e.elements;for(let r=0;r<16;r++)if(t[r]!==i[r])return!1;return!0}fromArray(e,t=0){for(let i=0;i<16;i++)this.elements[i]=e[i+t];return this}toArray(e=[],t=0){let i=this.elements;return e[t]=i[0],e[t+1]=i[1],e[t+2]=i[2],e[t+3]=i[3],e[t+4]=i[4],e[t+5]=i[5],e[t+6]=i[6],e[t+7]=i[7],e[t+8]=i[8],e[t+9]=i[9],e[t+10]=i[10],e[t+11]=i[11],e[t+12]=i[12],e[t+13]=i[13],e[t+14]=i[14],e[t+15]=i[15],e}},ms=new D,Yn=new dt,Lx=new D(0,0,0),Ux=new D(1,1,1),Ji=new D,rc=new D,In=new D,em=new dt,tm=new yn,fi=class n{constructor(e=0,t=0,i=0,r=n.DEFAULT_ORDER){this.isEuler=!0,this._x=e,this._y=t,this._z=i,this._order=r}get x(){return this._x}set x(e){this._x=e,this._onChangeCallback()}get y(){return this._y}set y(e){this._y=e,this._onChangeCallback()}get z(){return this._z}set z(e){this._z=e,this._onChangeCallback()}get order(){return this._order}set order(e){this._order=e,this._onChangeCallback()}set(e,t,i,r=this._order){return this._x=e,this._y=t,this._z=i,this._order=r,this._onChangeCallback(),this}clone(){return new this.constructor(this._x,this._y,this._z,this._order)}copy(e){return this._x=e._x,this._y=e._y,this._z=e._z,this._order=e._order,this._onChangeCallback(),this}setFromRotationMatrix(e,t=this._order,i=!0){let r=e.elements,s=r[0],o=r[4],a=r[8],c=r[1],l=r[5],u=r[9],d=r[2],f=r[6],p=r[10];switch(t){case"XYZ":this._y=Math.asin(je(a,-1,1)),Math.abs(a)<.9999999?(this._x=Math.atan2(-u,p),this._z=Math.atan2(-o,s)):(this._x=Math.atan2(f,l),this._z=0);break;case"YXZ":this._x=Math.asin(-je(u,-1,1)),Math.abs(u)<.9999999?(this._y=Math.atan2(a,p),this._z=Math.atan2(c,l)):(this._y=Math.atan2(-d,s),this._z=0);break;case"ZXY":this._x=Math.asin(je(f,-1,1)),Math.abs(f)<.9999999?(this._y=Math.atan2(-d,p),this._z=Math.atan2(-o,l)):(this._y=0,this._z=Math.atan2(c,s));break;case"ZYX":this._y=Math.asin(-je(d,-1,1)),Math.abs(d)<.9999999?(this._x=Math.atan2(f,p),this._z=Math.atan2(c,s)):(this._x=0,this._z=Math.atan2(-o,l));break;case"YZX":this._z=Math.asin(je(c,-1,1)),Math.abs(c)<.9999999?(this._x=Math.atan2(-u,l),this._y=Math.atan2(-d,s)):(this._x=0,this._y=Math.atan2(a,p));break;case"XZY":this._z=Math.asin(-je(o,-1,1)),Math.abs(o)<.9999999?(this._x=Math.atan2(f,l),this._y=Math.atan2(a,s)):(this._x=Math.atan2(-u,p),this._y=0);break;default:console.warn("THREE.Euler: .setFromRotationMatrix() encountered an unknown order: "+t)}return this._order=t,i===!0&&this._onChangeCallback(),this}setFromQuaternion(e,t,i){return em.makeRotationFromQuaternion(e),this.setFromRotationMatrix(em,t,i)}setFromVector3(e,t=this._order){return this.set(e.x,e.y,e.z,t)}reorder(e){return tm.setFromEuler(this),this.setFromQuaternion(tm,e)}equals(e){return e._x===this._x&&e._y===this._y&&e._z===this._z&&e._order===this._order}fromArray(e){return this._x=e[0],this._y=e[1],this._z=e[2],e[3]!==void 0&&(this._order=e[3]),this._onChangeCallback(),this}toArray(e=[],t=0){return e[t]=this._x,e[t+1]=this._y,e[t+2]=this._z,e[t+3]=this._order,e}_onChange(e){return this._onChangeCallback=e,this}_onChangeCallback(){}*[Symbol.iterator](){yield this._x,yield this._y,yield this._z,yield this._order}};fi.DEFAULT_ORDER="XYZ";var Ns=class{constructor(){this.mask=1}set(e){this.mask=(1<<e|0)>>>0}enable(e){this.mask|=1<<e|0}enableAll(){this.mask=-1}toggle(e){this.mask^=1<<e|0}disable(e){this.mask&=~(1<<e|0)}disableAll(){this.mask=0}test(e){return(this.mask&e.mask)!==0}isEnabled(e){return(this.mask&(1<<e|0))!==0}},Ox=0,nm=new D,gs=new yn,Ti=new dt,sc=new D,yo=new D,Fx=new D,kx=new yn,im=new D(1,0,0),rm=new D(0,1,0),sm=new D(0,0,1),om={type:"added"},Bx={type:"removed"},_s={type:"childadded",child:null},uh={type:"childremoved",child:null},Wt=class n extends li{constructor(){super(),this.isObject3D=!0,Object.defineProperty(this,"id",{value:Ox++}),this.uuid=Ii(),this.name="",this.type="Object3D",this.parent=null,this.children=[],this.up=n.DEFAULT_UP.clone();let e=new D,t=new fi,i=new yn,r=new D(1,1,1);function s(){i.setFromEuler(t,!1)}function o(){t.setFromQuaternion(i,void 0,!1)}t._onChange(s),i._onChange(o),Object.defineProperties(this,{position:{configurable:!0,enumerable:!0,value:e},rotation:{configurable:!0,enumerable:!0,value:t},quaternion:{configurable:!0,enumerable:!0,value:i},scale:{configurable:!0,enumerable:!0,value:r},modelViewMatrix:{value:new dt},normalMatrix:{value:new ze}}),this.matrix=new dt,this.matrixWorld=new dt,this.matrixAutoUpdate=n.DEFAULT_MATRIX_AUTO_UPDATE,this.matrixWorldAutoUpdate=n.DEFAULT_MATRIX_WORLD_AUTO_UPDATE,this.matrixWorldNeedsUpdate=!1,this.layers=new Ns,this.visible=!0,this.castShadow=!1,this.receiveShadow=!1,this.frustumCulled=!0,this.renderOrder=0,this.animations=[],this.customDepthMaterial=void 0,this.customDistanceMaterial=void 0,this.userData={}}onBeforeShadow(){}onAfterShadow(){}onBeforeRender(){}onAfterRender(){}applyMatrix4(e){this.matrixAutoUpdate&&this.updateMatrix(),this.matrix.premultiply(e),this.matrix.decompose(this.position,this.quaternion,this.scale)}applyQuaternion(e){return this.quaternion.premultiply(e),this}setRotationFromAxisAngle(e,t){this.quaternion.setFromAxisAngle(e,t)}setRotationFromEuler(e){this.quaternion.setFromEuler(e,!0)}setRotationFromMatrix(e){this.quaternion.setFromRotationMatrix(e)}setRotationFromQuaternion(e){this.quaternion.copy(e)}rotateOnAxis(e,t){return gs.setFromAxisAngle(e,t),this.quaternion.multiply(gs),this}rotateOnWorldAxis(e,t){return gs.setFromAxisAngle(e,t),this.quaternion.premultiply(gs),this}rotateX(e){return this.rotateOnAxis(im,e)}rotateY(e){return this.rotateOnAxis(rm,e)}rotateZ(e){return this.rotateOnAxis(sm,e)}translateOnAxis(e,t){return nm.copy(e).applyQuaternion(this.quaternion),this.position.add(nm.multiplyScalar(t)),this}translateX(e){return this.translateOnAxis(im,e)}translateY(e){return this.translateOnAxis(rm,e)}translateZ(e){return this.translateOnAxis(sm,e)}localToWorld(e){return this.updateWorldMatrix(!0,!1),e.applyMatrix4(this.matrixWorld)}worldToLocal(e){return this.updateWorldMatrix(!0,!1),e.applyMatrix4(Ti.copy(this.matrixWorld).invert())}lookAt(e,t,i){e.isVector3?sc.copy(e):sc.set(e,t,i);let r=this.parent;this.updateWorldMatrix(!0,!1),yo.setFromMatrixPosition(this.matrixWorld),this.isCamera||this.isLight?Ti.lookAt(yo,sc,this.up):Ti.lookAt(sc,yo,this.up),this.quaternion.setFromRotationMatrix(Ti),r&&(Ti.extractRotation(r.matrixWorld),gs.setFromRotationMatrix(Ti),this.quaternion.premultiply(gs.invert()))}add(e){if(arguments.length>1){for(let t=0;t<arguments.length;t++)this.add(arguments[t]);return this}return e===this?(console.error("THREE.Object3D.add: object can't be added as a child of itself.",e),this):(e&&e.isObject3D?(e.removeFromParent(),e.parent=this,this.children.push(e),e.dispatchEvent(om),_s.child=e,this.dispatchEvent(_s),_s.child=null):console.error("THREE.Object3D.add: object not an instance of THREE.Object3D.",e),this)}remove(e){if(arguments.length>1){for(let i=0;i<arguments.length;i++)this.remove(arguments[i]);return this}let t=this.children.indexOf(e);return t!==-1&&(e.parent=null,this.children.splice(t,1),e.dispatchEvent(Bx),uh.child=e,this.dispatchEvent(uh),uh.child=null),this}removeFromParent(){let e=this.parent;return e!==null&&e.remove(this),this}clear(){return this.remove(...this.children)}attach(e){return this.updateWorldMatrix(!0,!1),Ti.copy(this.matrixWorld).invert(),e.parent!==null&&(e.parent.updateWorldMatrix(!0,!1),Ti.multiply(e.parent.matrixWorld)),e.applyMatrix4(Ti),e.removeFromParent(),e.parent=this,this.children.push(e),e.updateWorldMatrix(!1,!0),e.dispatchEvent(om),_s.child=e,this.dispatchEvent(_s),_s.child=null,this}getObjectById(e){return this.getObjectByProperty("id",e)}getObjectByName(e){return this.getObjectByProperty("name",e)}getObjectByProperty(e,t){if(this[e]===t)return this;for(let i=0,r=this.children.length;i<r;i++){let o=this.children[i].getObjectByProperty(e,t);if(o!==void 0)return o}}getObjectsByProperty(e,t,i=[]){this[e]===t&&i.push(this);let r=this.children;for(let s=0,o=r.length;s<o;s++)r[s].getObjectsByProperty(e,t,i);return i}getWorldPosition(e){return this.updateWorldMatrix(!0,!1),e.setFromMatrixPosition(this.matrixWorld)}getWorldQuaternion(e){return this.updateWorldMatrix(!0,!1),this.matrixWorld.decompose(yo,e,Fx),e}getWorldScale(e){return this.updateWorldMatrix(!0,!1),this.matrixWorld.decompose(yo,kx,e),e}getWorldDirection(e){this.updateWorldMatrix(!0,!1);let t=this.matrixWorld.elements;return e.set(t[8],t[9],t[10]).normalize()}raycast(){}traverse(e){e(this);let t=this.children;for(let i=0,r=t.length;i<r;i++)t[i].traverse(e)}traverseVisible(e){if(this.visible===!1)return;e(this);let t=this.children;for(let i=0,r=t.length;i<r;i++)t[i].traverseVisible(e)}traverseAncestors(e){let t=this.parent;t!==null&&(e(t),t.traverseAncestors(e))}updateMatrix(){this.matrix.compose(this.position,this.quaternion,this.scale),this.matrixWorldNeedsUpdate=!0}updateMatrixWorld(e){this.matrixAutoUpdate&&this.updateMatrix(),(this.matrixWorldNeedsUpdate||e)&&(this.matrixWorldAutoUpdate===!0&&(this.parent===null?this.matrixWorld.copy(this.matrix):this.matrixWorld.multiplyMatrices(this.parent.matrixWorld,this.matrix)),this.matrixWorldNeedsUpdate=!1,e=!0);let t=this.children;for(let i=0,r=t.length;i<r;i++)t[i].updateMatrixWorld(e)}updateWorldMatrix(e,t){let i=this.parent;if(e===!0&&i!==null&&i.updateWorldMatrix(!0,!1),this.matrixAutoUpdate&&this.updateMatrix(),this.matrixWorldAutoUpdate===!0&&(this.parent===null?this.matrixWorld.copy(this.matrix):this.matrixWorld.multiplyMatrices(this.parent.matrixWorld,this.matrix)),t===!0){let r=this.children;for(let s=0,o=r.length;s<o;s++)r[s].updateWorldMatrix(!1,!0)}}toJSON(e){let t=e===void 0||typeof e=="string",i={};t&&(e={geometries:{},materials:{},textures:{},images:{},shapes:{},skeletons:{},animations:{},nodes:{}},i.metadata={version:4.7,type:"Object",generator:"Object3D.toJSON"});let r={};r.uuid=this.uuid,r.type=this.type,this.name!==""&&(r.name=this.name),this.castShadow===!0&&(r.castShadow=!0),this.receiveShadow===!0&&(r.receiveShadow=!0),this.visible===!1&&(r.visible=!1),this.frustumCulled===!1&&(r.frustumCulled=!1),this.renderOrder!==0&&(r.renderOrder=this.renderOrder),Object.keys(this.userData).length>0&&(r.userData=this.userData),r.layers=this.layers.mask,r.matrix=this.matrix.toArray(),r.up=this.up.toArray(),this.matrixAutoUpdate===!1&&(r.matrixAutoUpdate=!1),this.isInstancedMesh&&(r.type="InstancedMesh",r.count=this.count,r.instanceMatrix=this.instanceMatrix.toJSON(),this.instanceColor!==null&&(r.instanceColor=this.instanceColor.toJSON())),this.isBatchedMesh&&(r.type="BatchedMesh",r.perObjectFrustumCulled=this.perObjectFrustumCulled,r.sortObjects=this.sortObjects,r.drawRanges=this._drawRanges,r.reservedRanges=this._reservedRanges,r.geometryInfo=this._geometryInfo.map(a=>({...a,boundingBox:a.boundingBox?a.boundingBox.toJSON():void 0,boundingSphere:a.boundingSphere?a.boundingSphere.toJSON():void 0})),r.instanceInfo=this._instanceInfo.map(a=>({...a})),r.availableInstanceIds=this._availableInstanceIds.slice(),r.availableGeometryIds=this._availableGeometryIds.slice(),r.nextIndexStart=this._nextIndexStart,r.nextVertexStart=this._nextVertexStart,r.geometryCount=this._geometryCount,r.maxInstanceCount=this._maxInstanceCount,r.maxVertexCount=this._maxVertexCount,r.maxIndexCount=this._maxIndexCount,r.geometryInitialized=this._geometryInitialized,r.matricesTexture=this._matricesTexture.toJSON(e),r.indirectTexture=this._indirectTexture.toJSON(e),this._colorsTexture!==null&&(r.colorsTexture=this._colorsTexture.toJSON(e)),this.boundingSphere!==null&&(r.boundingSphere=this.boundingSphere.toJSON()),this.boundingBox!==null&&(r.boundingBox=this.boundingBox.toJSON()));function s(a,c){return a[c.uuid]===void 0&&(a[c.uuid]=c.toJSON(e)),c.uuid}if(this.isScene)this.background&&(this.background.isColor?r.background=this.background.toJSON():this.background.isTexture&&(r.background=this.background.toJSON(e).uuid)),this.environment&&this.environment.isTexture&&this.environment.isRenderTargetTexture!==!0&&(r.environment=this.environment.toJSON(e).uuid);else if(this.isMesh||this.isLine||this.isPoints){r.geometry=s(e.geometries,this.geometry);let a=this.geometry.parameters;if(a!==void 0&&a.shapes!==void 0){let c=a.shapes;if(Array.isArray(c))for(let l=0,u=c.length;l<u;l++){let d=c[l];s(e.shapes,d)}else s(e.shapes,c)}}if(this.isSkinnedMesh&&(r.bindMode=this.bindMode,r.bindMatrix=this.bindMatrix.toArray(),this.skeleton!==void 0&&(s(e.skeletons,this.skeleton),r.skeleton=this.skeleton.uuid)),this.material!==void 0)if(Array.isArray(this.material)){let a=[];for(let c=0,l=this.material.length;c<l;c++)a.push(s(e.materials,this.material[c]));r.material=a}else r.material=s(e.materials,this.material);if(this.children.length>0){r.children=[];for(let a=0;a<this.children.length;a++)r.children.push(this.children[a].toJSON(e).object)}if(this.animations.length>0){r.animations=[];for(let a=0;a<this.animations.length;a++){let c=this.animations[a];r.animations.push(s(e.animations,c))}}if(t){let a=o(e.geometries),c=o(e.materials),l=o(e.textures),u=o(e.images),d=o(e.shapes),f=o(e.skeletons),p=o(e.animations),_=o(e.nodes);a.length>0&&(i.geometries=a),c.length>0&&(i.materials=c),l.length>0&&(i.textures=l),u.length>0&&(i.images=u),d.length>0&&(i.shapes=d),f.length>0&&(i.skeletons=f),p.length>0&&(i.animations=p),_.length>0&&(i.nodes=_)}return i.object=r,i;function o(a){let c=[];for(let l in a){let u=a[l];delete u.metadata,c.push(u)}return c}}clone(e){return new this.constructor().copy(this,e)}copy(e,t=!0){if(this.name=e.name,this.up.copy(e.up),this.position.copy(e.position),this.rotation.order=e.rotation.order,this.quaternion.copy(e.quaternion),this.scale.copy(e.scale),this.matrix.copy(e.matrix),this.matrixWorld.copy(e.matrixWorld),this.matrixAutoUpdate=e.matrixAutoUpdate,this.matrixWorldAutoUpdate=e.matrixWorldAutoUpdate,this.matrixWorldNeedsUpdate=e.matrixWorldNeedsUpdate,this.layers.mask=e.layers.mask,this.visible=e.visible,this.castShadow=e.castShadow,this.receiveShadow=e.receiveShadow,this.frustumCulled=e.frustumCulled,this.renderOrder=e.renderOrder,this.animations=e.animations.slice(),this.userData=JSON.parse(JSON.stringify(e.userData)),t===!0)for(let i=0;i<e.children.length;i++){let r=e.children[i];this.add(r.clone())}return this}};Wt.DEFAULT_UP=new D(0,1,0);Wt.DEFAULT_MATRIX_AUTO_UPDATE=!0;Wt.DEFAULT_MATRIX_WORLD_AUTO_UPDATE=!0;var Zn=new D,Ai=new D,hh=new D,Ri=new D,ys=new D,vs=new D,am=new D,dh=new D,fh=new D,ph=new D,mh=new It,gh=new It,_h=new It,Ci=class n{constructor(e=new D,t=new D,i=new D){this.a=e,this.b=t,this.c=i}static getNormal(e,t,i,r){r.subVectors(i,t),Zn.subVectors(e,t),r.cross(Zn);let s=r.lengthSq();return s>0?r.multiplyScalar(1/Math.sqrt(s)):r.set(0,0,0)}static getBarycoord(e,t,i,r,s){Zn.subVectors(r,t),Ai.subVectors(i,t),hh.subVectors(e,t);let o=Zn.dot(Zn),a=Zn.dot(Ai),c=Zn.dot(hh),l=Ai.dot(Ai),u=Ai.dot(hh),d=o*l-a*a;if(d===0)return s.set(0,0,0),null;let f=1/d,p=(l*c-a*u)*f,_=(o*u-a*c)*f;return s.set(1-p-_,_,p)}static containsPoint(e,t,i,r){return this.getBarycoord(e,t,i,r,Ri)===null?!1:Ri.x>=0&&Ri.y>=0&&Ri.x+Ri.y<=1}static getInterpolation(e,t,i,r,s,o,a,c){return this.getBarycoord(e,t,i,r,Ri)===null?(c.x=0,c.y=0,"z"in c&&(c.z=0),"w"in c&&(c.w=0),null):(c.setScalar(0),c.addScaledVector(s,Ri.x),c.addScaledVector(o,Ri.y),c.addScaledVector(a,Ri.z),c)}static getInterpolatedAttribute(e,t,i,r,s,o){return mh.setScalar(0),gh.setScalar(0),_h.setScalar(0),mh.fromBufferAttribute(e,t),gh.fromBufferAttribute(e,i),_h.fromBufferAttribute(e,r),o.setScalar(0),o.addScaledVector(mh,s.x),o.addScaledVector(gh,s.y),o.addScaledVector(_h,s.z),o}static isFrontFacing(e,t,i,r){return Zn.subVectors(i,t),Ai.subVectors(e,t),Zn.cross(Ai).dot(r)<0}set(e,t,i){return this.a.copy(e),this.b.copy(t),this.c.copy(i),this}setFromPointsAndIndices(e,t,i,r){return this.a.copy(e[t]),this.b.copy(e[i]),this.c.copy(e[r]),this}setFromAttributeAndIndices(e,t,i,r){return this.a.fromBufferAttribute(e,t),this.b.fromBufferAttribute(e,i),this.c.fromBufferAttribute(e,r),this}clone(){return new this.constructor().copy(this)}copy(e){return this.a.copy(e.a),this.b.copy(e.b),this.c.copy(e.c),this}getArea(){return Zn.subVectors(this.c,this.b),Ai.subVectors(this.a,this.b),Zn.cross(Ai).length()*.5}getMidpoint(e){return e.addVectors(this.a,this.b).add(this.c).multiplyScalar(1/3)}getNormal(e){return n.getNormal(this.a,this.b,this.c,e)}getPlane(e){return e.setFromCoplanarPoints(this.a,this.b,this.c)}getBarycoord(e,t){return n.getBarycoord(e,this.a,this.b,this.c,t)}getInterpolation(e,t,i,r,s){return n.getInterpolation(e,this.a,this.b,this.c,t,i,r,s)}containsPoint(e){return n.containsPoint(e,this.a,this.b,this.c)}isFrontFacing(e){return n.isFrontFacing(this.a,this.b,this.c,e)}intersectsBox(e){return e.intersectsTriangle(this)}closestPointToPoint(e,t){let i=this.a,r=this.b,s=this.c,o,a;ys.subVectors(r,i),vs.subVectors(s,i),dh.subVectors(e,i);let c=ys.dot(dh),l=vs.dot(dh);if(c<=0&&l<=0)return t.copy(i);fh.subVectors(e,r);let u=ys.dot(fh),d=vs.dot(fh);if(u>=0&&d<=u)return t.copy(r);let f=c*d-u*l;if(f<=0&&c>=0&&u<=0)return o=c/(c-u),t.copy(i).addScaledVector(ys,o);ph.subVectors(e,s);let p=ys.dot(ph),_=vs.dot(ph);if(_>=0&&p<=_)return t.copy(s);let g=p*l-c*_;if(g<=0&&l>=0&&_<=0)return a=l/(l-_),t.copy(i).addScaledVector(vs,a);let m=u*_-p*d;if(m<=0&&d-u>=0&&p-_>=0)return am.subVectors(s,r),a=(d-u)/(d-u+(p-_)),t.copy(r).addScaledVector(am,a);let h=1/(m+g+f);return o=g*h,a=f*h,t.copy(i).addScaledVector(ys,o).addScaledVector(vs,a)}equals(e){return e.a.equals(this.a)&&e.b.equals(this.b)&&e.c.equals(this.c)}},fg={aliceblue:15792383,antiquewhite:16444375,aqua:65535,aquamarine:8388564,azure:15794175,beige:16119260,bisque:16770244,black:0,blanchedalmond:16772045,blue:255,blueviolet:9055202,brown:10824234,burlywood:14596231,cadetblue:6266528,chartreuse:8388352,chocolate:13789470,coral:16744272,cornflowerblue:6591981,cornsilk:16775388,crimson:14423100,cyan:65535,darkblue:139,darkcyan:35723,darkgoldenrod:12092939,darkgray:11119017,darkgreen:25600,darkgrey:11119017,darkkhaki:12433259,darkmagenta:9109643,darkolivegreen:5597999,darkorange:16747520,darkorchid:10040012,darkred:9109504,darksalmon:15308410,darkseagreen:9419919,darkslateblue:4734347,darkslategray:3100495,darkslategrey:3100495,darkturquoise:52945,darkviolet:9699539,deeppink:16716947,deepskyblue:49151,dimgray:6908265,dimgrey:6908265,dodgerblue:2003199,firebrick:11674146,floralwhite:16775920,forestgreen:2263842,fuchsia:16711935,gainsboro:14474460,ghostwhite:16316671,gold:16766720,goldenrod:14329120,gray:8421504,green:32768,greenyellow:11403055,grey:8421504,honeydew:15794160,hotpink:16738740,indianred:13458524,indigo:4915330,ivory:16777200,khaki:15787660,lavender:15132410,lavenderblush:16773365,lawngreen:8190976,lemonchiffon:16775885,lightblue:11393254,lightcoral:15761536,lightcyan:14745599,lightgoldenrodyellow:16448210,lightgray:13882323,lightgreen:9498256,lightgrey:13882323,lightpink:16758465,lightsalmon:16752762,lightseagreen:2142890,lightskyblue:8900346,lightslategray:7833753,lightslategrey:7833753,lightsteelblue:11584734,lightyellow:16777184,lime:65280,limegreen:3329330,linen:16445670,magenta:16711935,maroon:8388608,mediumaquamarine:6737322,mediumblue:205,mediumorchid:12211667,mediumpurple:9662683,mediumseagreen:3978097,mediumslateblue:8087790,mediumspringgreen:64154,mediumturquoise:4772300,mediumvioletred:13047173,midnightblue:1644912,mintcream:16121850,mistyrose:16770273,moccasin:16770229,navajowhite:16768685,navy:128,oldlace:16643558,olive:8421376,olivedrab:7048739,orange:16753920,orangered:16729344,orchid:14315734,palegoldenrod:15657130,palegreen:10025880,paleturquoise:11529966,palevioletred:14381203,papayawhip:16773077,peachpuff:16767673,peru:13468991,pink:16761035,plum:14524637,powderblue:11591910,purple:8388736,rebeccapurple:6697881,red:16711680,rosybrown:12357519,royalblue:4286945,saddlebrown:9127187,salmon:16416882,sandybrown:16032864,seagreen:3050327,seashell:16774638,sienna:10506797,silver:12632256,skyblue:8900331,slateblue:6970061,slategray:7372944,slategrey:7372944,snow:16775930,springgreen:65407,steelblue:4620980,tan:13808780,teal:32896,thistle:14204888,tomato:16737095,turquoise:4251856,violet:15631086,wheat:16113331,white:16777215,whitesmoke:16119285,yellow:16776960,yellowgreen:10145074},Qi={h:0,s:0,l:0},oc={h:0,s:0,l:0};function yh(n,e,t){return t<0&&(t+=1),t>1&&(t-=1),t<1/6?n+(e-n)*6*t:t<1/2?e:t<2/3?n+(e-n)*6*(2/3-t):n}var Je=class{constructor(e,t,i){return this.isColor=!0,this.r=1,this.g=1,this.b=1,this.set(e,t,i)}set(e,t,i){if(t===void 0&&i===void 0){let r=e;r&&r.isColor?this.copy(r):typeof r=="number"?this.setHex(r):typeof r=="string"&&this.setStyle(r)}else this.setRGB(e,t,i);return this}setScalar(e){return this.r=e,this.g=e,this.b=e,this}setHex(e,t=Qt){return e=Math.floor(e),this.r=(e>>16&255)/255,this.g=(e>>8&255)/255,this.b=(e&255)/255,rt.colorSpaceToWorking(this,t),this}setRGB(e,t,i,r=rt.workingColorSpace){return this.r=e,this.g=t,this.b=i,rt.colorSpaceToWorking(this,r),this}setHSL(e,t,i,r=rt.workingColorSpace){if(e=Xh(e,1),t=je(t,0,1),i=je(i,0,1),t===0)this.r=this.g=this.b=i;else{let s=i<=.5?i*(1+t):i+t-i*t,o=2*i-s;this.r=yh(o,s,e+1/3),this.g=yh(o,s,e),this.b=yh(o,s,e-1/3)}return rt.colorSpaceToWorking(this,r),this}setStyle(e,t=Qt){function i(s){s!==void 0&&parseFloat(s)<1&&console.warn("THREE.Color: Alpha component of "+e+" will be ignored.")}let r;if(r=/^(\w+)\(([^\)]*)\)/.exec(e)){let s,o=r[1],a=r[2];switch(o){case"rgb":case"rgba":if(s=/^\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*(?:,\s*(\d*\.?\d+)\s*)?$/.exec(a))return i(s[4]),this.setRGB(Math.min(255,parseInt(s[1],10))/255,Math.min(255,parseInt(s[2],10))/255,Math.min(255,parseInt(s[3],10))/255,t);if(s=/^\s*(\d+)\%\s*,\s*(\d+)\%\s*,\s*(\d+)\%\s*(?:,\s*(\d*\.?\d+)\s*)?$/.exec(a))return i(s[4]),this.setRGB(Math.min(100,parseInt(s[1],10))/100,Math.min(100,parseInt(s[2],10))/100,Math.min(100,parseInt(s[3],10))/100,t);break;case"hsl":case"hsla":if(s=/^\s*(\d*\.?\d+)\s*,\s*(\d*\.?\d+)\%\s*,\s*(\d*\.?\d+)\%\s*(?:,\s*(\d*\.?\d+)\s*)?$/.exec(a))return i(s[4]),this.setHSL(parseFloat(s[1])/360,parseFloat(s[2])/100,parseFloat(s[3])/100,t);break;default:console.warn("THREE.Color: Unknown color model "+e)}}else if(r=/^\#([A-Fa-f\d]+)$/.exec(e)){let s=r[1],o=s.length;if(o===3)return this.setRGB(parseInt(s.charAt(0),16)/15,parseInt(s.charAt(1),16)/15,parseInt(s.charAt(2),16)/15,t);if(o===6)return this.setHex(parseInt(s,16),t);console.warn("THREE.Color: Invalid hex color "+e)}else if(e&&e.length>0)return this.setColorName(e,t);return this}setColorName(e,t=Qt){let i=fg[e.toLowerCase()];return i!==void 0?this.setHex(i,t):console.warn("THREE.Color: Unknown color "+e),this}clone(){return new this.constructor(this.r,this.g,this.b)}copy(e){return this.r=e.r,this.g=e.g,this.b=e.b,this}copySRGBToLinear(e){return this.r=Di(e.r),this.g=Di(e.g),this.b=Di(e.b),this}copyLinearToSRGB(e){return this.r=Rs(e.r),this.g=Rs(e.g),this.b=Rs(e.b),this}convertSRGBToLinear(){return this.copySRGBToLinear(this),this}convertLinearToSRGB(){return this.copyLinearToSRGB(this),this}getHex(e=Qt){return rt.workingToColorSpace(Jt.copy(this),e),Math.round(je(Jt.r*255,0,255))*65536+Math.round(je(Jt.g*255,0,255))*256+Math.round(je(Jt.b*255,0,255))}getHexString(e=Qt){return("000000"+this.getHex(e).toString(16)).slice(-6)}getHSL(e,t=rt.workingColorSpace){rt.workingToColorSpace(Jt.copy(this),t);let i=Jt.r,r=Jt.g,s=Jt.b,o=Math.max(i,r,s),a=Math.min(i,r,s),c,l,u=(a+o)/2;if(a===o)c=0,l=0;else{let d=o-a;switch(l=u<=.5?d/(o+a):d/(2-o-a),o){case i:c=(r-s)/d+(r<s?6:0);break;case r:c=(s-i)/d+2;break;case s:c=(i-r)/d+4;break}c/=6}return e.h=c,e.s=l,e.l=u,e}getRGB(e,t=rt.workingColorSpace){return rt.workingToColorSpace(Jt.copy(this),t),e.r=Jt.r,e.g=Jt.g,e.b=Jt.b,e}getStyle(e=Qt){rt.workingToColorSpace(Jt.copy(this),e);let t=Jt.r,i=Jt.g,r=Jt.b;return e!==Qt?`color(${e} ${t.toFixed(3)} ${i.toFixed(3)} ${r.toFixed(3)})`:`rgb(${Math.round(t*255)},${Math.round(i*255)},${Math.round(r*255)})`}offsetHSL(e,t,i){return this.getHSL(Qi),this.setHSL(Qi.h+e,Qi.s+t,Qi.l+i)}add(e){return this.r+=e.r,this.g+=e.g,this.b+=e.b,this}addColors(e,t){return this.r=e.r+t.r,this.g=e.g+t.g,this.b=e.b+t.b,this}addScalar(e){return this.r+=e,this.g+=e,this.b+=e,this}sub(e){return this.r=Math.max(0,this.r-e.r),this.g=Math.max(0,this.g-e.g),this.b=Math.max(0,this.b-e.b),this}multiply(e){return this.r*=e.r,this.g*=e.g,this.b*=e.b,this}multiplyScalar(e){return this.r*=e,this.g*=e,this.b*=e,this}lerp(e,t){return this.r+=(e.r-this.r)*t,this.g+=(e.g-this.g)*t,this.b+=(e.b-this.b)*t,this}lerpColors(e,t,i){return this.r=e.r+(t.r-e.r)*i,this.g=e.g+(t.g-e.g)*i,this.b=e.b+(t.b-e.b)*i,this}lerpHSL(e,t){this.getHSL(Qi),e.getHSL(oc);let i=Ao(Qi.h,oc.h,t),r=Ao(Qi.s,oc.s,t),s=Ao(Qi.l,oc.l,t);return this.setHSL(i,r,s),this}setFromVector3(e){return this.r=e.x,this.g=e.y,this.b=e.z,this}applyMatrix3(e){let t=this.r,i=this.g,r=this.b,s=e.elements;return this.r=s[0]*t+s[3]*i+s[6]*r,this.g=s[1]*t+s[4]*i+s[7]*r,this.b=s[2]*t+s[5]*i+s[8]*r,this}equals(e){return e.r===this.r&&e.g===this.g&&e.b===this.b}fromArray(e,t=0){return this.r=e[t],this.g=e[t+1],this.b=e[t+2],this}toArray(e=[],t=0){return e[t]=this.r,e[t+1]=this.g,e[t+2]=this.b,e}fromBufferAttribute(e,t){return this.r=e.getX(t),this.g=e.getY(t),this.b=e.getZ(t),this}toJSON(){return this.getHex()}*[Symbol.iterator](){yield this.r,yield this.g,yield this.b}},Jt=new Je;Je.NAMES=fg;var zx=0,pi=class extends li{constructor(){super(),this.isMaterial=!0,Object.defineProperty(this,"id",{value:zx++}),this.uuid=Ii(),this.name="",this.type="Material",this.blending=Nr,this.side=Ni,this.vertexColors=!1,this.opacity=1,this.transparent=!1,this.alphaHash=!1,this.blendSrc=Tc,this.blendDst=Ac,this.blendEquation=nr,this.blendSrcAlpha=null,this.blendDstAlpha=null,this.blendEquationAlpha=null,this.blendColor=new Je(0,0,0),this.blendAlpha=0,this.depthFunc=Lr,this.depthTest=!0,this.depthWrite=!0,this.stencilWriteMask=255,this.stencilFunc=Ah,this.stencilRef=0,this.stencilFuncMask=255,this.stencilFail=Dr,this.stencilZFail=Dr,this.stencilZPass=Dr,this.stencilWrite=!1,this.clippingPlanes=null,this.clipIntersection=!1,this.clipShadows=!1,this.shadowSide=null,this.colorWrite=!0,this.precision=null,this.polygonOffset=!1,this.polygonOffsetFactor=0,this.polygonOffsetUnits=0,this.dithering=!1,this.alphaToCoverage=!1,this.premultipliedAlpha=!1,this.forceSinglePass=!1,this.allowOverride=!0,this.visible=!0,this.toneMapped=!0,this.userData={},this.version=0,this._alphaTest=0}get alphaTest(){return this._alphaTest}set alphaTest(e){this._alphaTest>0!=e>0&&this.version++,this._alphaTest=e}onBeforeRender(){}onBeforeCompile(){}customProgramCacheKey(){return this.onBeforeCompile.toString()}setValues(e){if(e!==void 0)for(let t in e){let i=e[t];if(i===void 0){console.warn(`THREE.Material: parameter '${t}' has value of undefined.`);continue}let r=this[t];if(r===void 0){console.warn(`THREE.Material: '${t}' is not a property of THREE.${this.type}.`);continue}r&&r.isColor?r.set(i):r&&r.isVector3&&i&&i.isVector3?r.copy(i):this[t]=i}}toJSON(e){let t=e===void 0||typeof e=="string";t&&(e={textures:{},images:{}});let i={metadata:{version:4.7,type:"Material",generator:"Material.toJSON"}};i.uuid=this.uuid,i.type=this.type,this.name!==""&&(i.name=this.name),this.color&&this.color.isColor&&(i.color=this.color.getHex()),this.roughness!==void 0&&(i.roughness=this.roughness),this.metalness!==void 0&&(i.metalness=this.metalness),this.sheen!==void 0&&(i.sheen=this.sheen),this.sheenColor&&this.sheenColor.isColor&&(i.sheenColor=this.sheenColor.getHex()),this.sheenRoughness!==void 0&&(i.sheenRoughness=this.sheenRoughness),this.emissive&&this.emissive.isColor&&(i.emissive=this.emissive.getHex()),this.emissiveIntensity!==void 0&&this.emissiveIntensity!==1&&(i.emissiveIntensity=this.emissiveIntensity),this.specular&&this.specular.isColor&&(i.specular=this.specular.getHex()),this.specularIntensity!==void 0&&(i.specularIntensity=this.specularIntensity),this.specularColor&&this.specularColor.isColor&&(i.specularColor=this.specularColor.getHex()),this.shininess!==void 0&&(i.shininess=this.shininess),this.clearcoat!==void 0&&(i.clearcoat=this.clearcoat),this.clearcoatRoughness!==void 0&&(i.clearcoatRoughness=this.clearcoatRoughness),this.clearcoatMap&&this.clearcoatMap.isTexture&&(i.clearcoatMap=this.clearcoatMap.toJSON(e).uuid),this.clearcoatRoughnessMap&&this.clearcoatRoughnessMap.isTexture&&(i.clearcoatRoughnessMap=this.clearcoatRoughnessMap.toJSON(e).uuid),this.clearcoatNormalMap&&this.clearcoatNormalMap.isTexture&&(i.clearcoatNormalMap=this.clearcoatNormalMap.toJSON(e).uuid,i.clearcoatNormalScale=this.clearcoatNormalScale.toArray()),this.sheenColorMap&&this.sheenColorMap.isTexture&&(i.sheenColorMap=this.sheenColorMap.toJSON(e).uuid),this.sheenRoughnessMap&&this.sheenRoughnessMap.isTexture&&(i.sheenRoughnessMap=this.sheenRoughnessMap.toJSON(e).uuid),this.dispersion!==void 0&&(i.dispersion=this.dispersion),this.iridescence!==void 0&&(i.iridescence=this.iridescence),this.iridescenceIOR!==void 0&&(i.iridescenceIOR=this.iridescenceIOR),this.iridescenceThicknessRange!==void 0&&(i.iridescenceThicknessRange=this.iridescenceThicknessRange),this.iridescenceMap&&this.iridescenceMap.isTexture&&(i.iridescenceMap=this.iridescenceMap.toJSON(e).uuid),this.iridescenceThicknessMap&&this.iridescenceThicknessMap.isTexture&&(i.iridescenceThicknessMap=this.iridescenceThicknessMap.toJSON(e).uuid),this.anisotropy!==void 0&&(i.anisotropy=this.anisotropy),this.anisotropyRotation!==void 0&&(i.anisotropyRotation=this.anisotropyRotation),this.anisotropyMap&&this.anisotropyMap.isTexture&&(i.anisotropyMap=this.anisotropyMap.toJSON(e).uuid),this.map&&this.map.isTexture&&(i.map=this.map.toJSON(e).uuid),this.matcap&&this.matcap.isTexture&&(i.matcap=this.matcap.toJSON(e).uuid),this.alphaMap&&this.alphaMap.isTexture&&(i.alphaMap=this.alphaMap.toJSON(e).uuid),this.lightMap&&this.lightMap.isTexture&&(i.lightMap=this.lightMap.toJSON(e).uuid,i.lightMapIntensity=this.lightMapIntensity),this.aoMap&&this.aoMap.isTexture&&(i.aoMap=this.aoMap.toJSON(e).uuid,i.aoMapIntensity=this.aoMapIntensity),this.bumpMap&&this.bumpMap.isTexture&&(i.bumpMap=this.bumpMap.toJSON(e).uuid,i.bumpScale=this.bumpScale),this.normalMap&&this.normalMap.isTexture&&(i.normalMap=this.normalMap.toJSON(e).uuid,i.normalMapType=this.normalMapType,i.normalScale=this.normalScale.toArray()),this.displacementMap&&this.displacementMap.isTexture&&(i.displacementMap=this.displacementMap.toJSON(e).uuid,i.displacementScale=this.displacementScale,i.displacementBias=this.displacementBias),this.roughnessMap&&this.roughnessMap.isTexture&&(i.roughnessMap=this.roughnessMap.toJSON(e).uuid),this.metalnessMap&&this.metalnessMap.isTexture&&(i.metalnessMap=this.metalnessMap.toJSON(e).uuid),this.emissiveMap&&this.emissiveMap.isTexture&&(i.emissiveMap=this.emissiveMap.toJSON(e).uuid),this.specularMap&&this.specularMap.isTexture&&(i.specularMap=this.specularMap.toJSON(e).uuid),this.specularIntensityMap&&this.specularIntensityMap.isTexture&&(i.specularIntensityMap=this.specularIntensityMap.toJSON(e).uuid),this.specularColorMap&&this.specularColorMap.isTexture&&(i.specularColorMap=this.specularColorMap.toJSON(e).uuid),this.envMap&&this.envMap.isTexture&&(i.envMap=this.envMap.toJSON(e).uuid,this.combine!==void 0&&(i.combine=this.combine)),this.envMapRotation!==void 0&&(i.envMapRotation=this.envMapRotation.toArray()),this.envMapIntensity!==void 0&&(i.envMapIntensity=this.envMapIntensity),this.reflectivity!==void 0&&(i.reflectivity=this.reflectivity),this.refractionRatio!==void 0&&(i.refractionRatio=this.refractionRatio),this.gradientMap&&this.gradientMap.isTexture&&(i.gradientMap=this.gradientMap.toJSON(e).uuid),this.transmission!==void 0&&(i.transmission=this.transmission),this.transmissionMap&&this.transmissionMap.isTexture&&(i.transmissionMap=this.transmissionMap.toJSON(e).uuid),this.thickness!==void 0&&(i.thickness=this.thickness),this.thicknessMap&&this.thicknessMap.isTexture&&(i.thicknessMap=this.thicknessMap.toJSON(e).uuid),this.attenuationDistance!==void 0&&this.attenuationDistance!==1/0&&(i.attenuationDistance=this.attenuationDistance),this.attenuationColor!==void 0&&(i.attenuationColor=this.attenuationColor.getHex()),this.size!==void 0&&(i.size=this.size),this.shadowSide!==null&&(i.shadowSide=this.shadowSide),this.sizeAttenuation!==void 0&&(i.sizeAttenuation=this.sizeAttenuation),this.blending!==Nr&&(i.blending=this.blending),this.side!==Ni&&(i.side=this.side),this.vertexColors===!0&&(i.vertexColors=!0),this.opacity<1&&(i.opacity=this.opacity),this.transparent===!0&&(i.transparent=!0),this.blendSrc!==Tc&&(i.blendSrc=this.blendSrc),this.blendDst!==Ac&&(i.blendDst=this.blendDst),this.blendEquation!==nr&&(i.blendEquation=this.blendEquation),this.blendSrcAlpha!==null&&(i.blendSrcAlpha=this.blendSrcAlpha),this.blendDstAlpha!==null&&(i.blendDstAlpha=this.blendDstAlpha),this.blendEquationAlpha!==null&&(i.blendEquationAlpha=this.blendEquationAlpha),this.blendColor&&this.blendColor.isColor&&(i.blendColor=this.blendColor.getHex()),this.blendAlpha!==0&&(i.blendAlpha=this.blendAlpha),this.depthFunc!==Lr&&(i.depthFunc=this.depthFunc),this.depthTest===!1&&(i.depthTest=this.depthTest),this.depthWrite===!1&&(i.depthWrite=this.depthWrite),this.colorWrite===!1&&(i.colorWrite=this.colorWrite),this.stencilWriteMask!==255&&(i.stencilWriteMask=this.stencilWriteMask),this.stencilFunc!==Ah&&(i.stencilFunc=this.stencilFunc),this.stencilRef!==0&&(i.stencilRef=this.stencilRef),this.stencilFuncMask!==255&&(i.stencilFuncMask=this.stencilFuncMask),this.stencilFail!==Dr&&(i.stencilFail=this.stencilFail),this.stencilZFail!==Dr&&(i.stencilZFail=this.stencilZFail),this.stencilZPass!==Dr&&(i.stencilZPass=this.stencilZPass),this.stencilWrite===!0&&(i.stencilWrite=this.stencilWrite),this.rotation!==void 0&&this.rotation!==0&&(i.rotation=this.rotation),this.polygonOffset===!0&&(i.polygonOffset=!0),this.polygonOffsetFactor!==0&&(i.polygonOffsetFactor=this.polygonOffsetFactor),this.polygonOffsetUnits!==0&&(i.polygonOffsetUnits=this.polygonOffsetUnits),this.linewidth!==void 0&&this.linewidth!==1&&(i.linewidth=this.linewidth),this.dashSize!==void 0&&(i.dashSize=this.dashSize),this.gapSize!==void 0&&(i.gapSize=this.gapSize),this.scale!==void 0&&(i.scale=this.scale),this.dithering===!0&&(i.dithering=!0),this.alphaTest>0&&(i.alphaTest=this.alphaTest),this.alphaHash===!0&&(i.alphaHash=!0),this.alphaToCoverage===!0&&(i.alphaToCoverage=!0),this.premultipliedAlpha===!0&&(i.premultipliedAlpha=!0),this.forceSinglePass===!0&&(i.forceSinglePass=!0),this.wireframe===!0&&(i.wireframe=!0),this.wireframeLinewidth>1&&(i.wireframeLinewidth=this.wireframeLinewidth),this.wireframeLinecap!=="round"&&(i.wireframeLinecap=this.wireframeLinecap),this.wireframeLinejoin!=="round"&&(i.wireframeLinejoin=this.wireframeLinejoin),this.flatShading===!0&&(i.flatShading=!0),this.visible===!1&&(i.visible=!1),this.toneMapped===!1&&(i.toneMapped=!1),this.fog===!1&&(i.fog=!1),Object.keys(this.userData).length>0&&(i.userData=this.userData);function r(s){let o=[];for(let a in s){let c=s[a];delete c.metadata,o.push(c)}return o}if(t){let s=r(e.textures),o=r(e.images);s.length>0&&(i.textures=s),o.length>0&&(i.images=o)}return i}clone(){return new this.constructor().copy(this)}copy(e){this.name=e.name,this.blending=e.blending,this.side=e.side,this.vertexColors=e.vertexColors,this.opacity=e.opacity,this.transparent=e.transparent,this.blendSrc=e.blendSrc,this.blendDst=e.blendDst,this.blendEquation=e.blendEquation,this.blendSrcAlpha=e.blendSrcAlpha,this.blendDstAlpha=e.blendDstAlpha,this.blendEquationAlpha=e.blendEquationAlpha,this.blendColor.copy(e.blendColor),this.blendAlpha=e.blendAlpha,this.depthFunc=e.depthFunc,this.depthTest=e.depthTest,this.depthWrite=e.depthWrite,this.stencilWriteMask=e.stencilWriteMask,this.stencilFunc=e.stencilFunc,this.stencilRef=e.stencilRef,this.stencilFuncMask=e.stencilFuncMask,this.stencilFail=e.stencilFail,this.stencilZFail=e.stencilZFail,this.stencilZPass=e.stencilZPass,this.stencilWrite=e.stencilWrite;let t=e.clippingPlanes,i=null;if(t!==null){let r=t.length;i=new Array(r);for(let s=0;s!==r;++s)i[s]=t[s].clone()}return this.clippingPlanes=i,this.clipIntersection=e.clipIntersection,this.clipShadows=e.clipShadows,this.shadowSide=e.shadowSide,this.colorWrite=e.colorWrite,this.precision=e.precision,this.polygonOffset=e.polygonOffset,this.polygonOffsetFactor=e.polygonOffsetFactor,this.polygonOffsetUnits=e.polygonOffsetUnits,this.dithering=e.dithering,this.alphaTest=e.alphaTest,this.alphaHash=e.alphaHash,this.alphaToCoverage=e.alphaToCoverage,this.premultipliedAlpha=e.premultipliedAlpha,this.forceSinglePass=e.forceSinglePass,this.visible=e.visible,this.toneMapped=e.toneMapped,this.userData=JSON.parse(JSON.stringify(e.userData)),this}dispose(){this.dispatchEvent({type:"dispose"})}set needsUpdate(e){e===!0&&this.version++}},zn=class extends pi{constructor(e){super(),this.isMeshBasicMaterial=!0,this.type="MeshBasicMaterial",this.color=new Je(16777215),this.map=null,this.lightMap=null,this.lightMapIntensity=1,this.aoMap=null,this.aoMapIntensity=1,this.specularMap=null,this.alphaMap=null,this.envMap=null,this.envMapRotation=new fi,this.combine=Oh,this.reflectivity=1,this.refractionRatio=.98,this.wireframe=!1,this.wireframeLinewidth=1,this.wireframeLinecap="round",this.wireframeLinejoin="round",this.fog=!0,this.setValues(e)}copy(e){return super.copy(e),this.color.copy(e.color),this.map=e.map,this.lightMap=e.lightMap,this.lightMapIntensity=e.lightMapIntensity,this.aoMap=e.aoMap,this.aoMapIntensity=e.aoMapIntensity,this.specularMap=e.specularMap,this.alphaMap=e.alphaMap,this.envMap=e.envMap,this.envMapRotation.copy(e.envMapRotation),this.combine=e.combine,this.reflectivity=e.reflectivity,this.refractionRatio=e.refractionRatio,this.wireframe=e.wireframe,this.wireframeLinewidth=e.wireframeLinewidth,this.wireframeLinecap=e.wireframeLinecap,this.wireframeLinejoin=e.wireframeLinejoin,this.fog=e.fog,this}};var Ut=new D,ac=new Re,Vx=0,un=class{constructor(e,t,i=!1){if(Array.isArray(e))throw new TypeError("THREE.BufferAttribute: array should be a Typed Array.");this.isBufferAttribute=!0,Object.defineProperty(this,"id",{value:Vx++}),this.name="",this.array=e,this.itemSize=t,this.count=e!==void 0?e.length/t:0,this.normalized=i,this.usage=Ic,this.updateRanges=[],this.gpuType=ti,this.version=0}onUploadCallback(){}set needsUpdate(e){e===!0&&this.version++}setUsage(e){return this.usage=e,this}addUpdateRange(e,t){this.updateRanges.push({start:e,count:t})}clearUpdateRanges(){this.updateRanges.length=0}copy(e){return this.name=e.name,this.array=new e.array.constructor(e.array),this.itemSize=e.itemSize,this.count=e.count,this.normalized=e.normalized,this.usage=e.usage,this.gpuType=e.gpuType,this}copyAt(e,t,i){e*=this.itemSize,i*=t.itemSize;for(let r=0,s=this.itemSize;r<s;r++)this.array[e+r]=t.array[i+r];return this}copyArray(e){return this.array.set(e),this}applyMatrix3(e){if(this.itemSize===2)for(let t=0,i=this.count;t<i;t++)ac.fromBufferAttribute(this,t),ac.applyMatrix3(e),this.setXY(t,ac.x,ac.y);else if(this.itemSize===3)for(let t=0,i=this.count;t<i;t++)Ut.fromBufferAttribute(this,t),Ut.applyMatrix3(e),this.setXYZ(t,Ut.x,Ut.y,Ut.z);return this}applyMatrix4(e){for(let t=0,i=this.count;t<i;t++)Ut.fromBufferAttribute(this,t),Ut.applyMatrix4(e),this.setXYZ(t,Ut.x,Ut.y,Ut.z);return this}applyNormalMatrix(e){for(let t=0,i=this.count;t<i;t++)Ut.fromBufferAttribute(this,t),Ut.applyNormalMatrix(e),this.setXYZ(t,Ut.x,Ut.y,Ut.z);return this}transformDirection(e){for(let t=0,i=this.count;t<i;t++)Ut.fromBufferAttribute(this,t),Ut.transformDirection(e),this.setXYZ(t,Ut.x,Ut.y,Ut.z);return this}set(e,t=0){return this.array.set(e,t),this}getComponent(e,t){let i=this.array[e*this.itemSize+t];return this.normalized&&(i=Kn(i,this.array)),i}setComponent(e,t,i){return this.normalized&&(i=ut(i,this.array)),this.array[e*this.itemSize+t]=i,this}getX(e){let t=this.array[e*this.itemSize];return this.normalized&&(t=Kn(t,this.array)),t}setX(e,t){return this.normalized&&(t=ut(t,this.array)),this.array[e*this.itemSize]=t,this}getY(e){let t=this.array[e*this.itemSize+1];return this.normalized&&(t=Kn(t,this.array)),t}setY(e,t){return this.normalized&&(t=ut(t,this.array)),this.array[e*this.itemSize+1]=t,this}getZ(e){let t=this.array[e*this.itemSize+2];return this.normalized&&(t=Kn(t,this.array)),t}setZ(e,t){return this.normalized&&(t=ut(t,this.array)),this.array[e*this.itemSize+2]=t,this}getW(e){let t=this.array[e*this.itemSize+3];return this.normalized&&(t=Kn(t,this.array)),t}setW(e,t){return this.normalized&&(t=ut(t,this.array)),this.array[e*this.itemSize+3]=t,this}setXY(e,t,i){return e*=this.itemSize,this.normalized&&(t=ut(t,this.array),i=ut(i,this.array)),this.array[e+0]=t,this.array[e+1]=i,this}setXYZ(e,t,i,r){return e*=this.itemSize,this.normalized&&(t=ut(t,this.array),i=ut(i,this.array),r=ut(r,this.array)),this.array[e+0]=t,this.array[e+1]=i,this.array[e+2]=r,this}setXYZW(e,t,i,r,s){return e*=this.itemSize,this.normalized&&(t=ut(t,this.array),i=ut(i,this.array),r=ut(r,this.array),s=ut(s,this.array)),this.array[e+0]=t,this.array[e+1]=i,this.array[e+2]=r,this.array[e+3]=s,this}onUpload(e){return this.onUploadCallback=e,this}clone(){return new this.constructor(this.array,this.itemSize).copy(this)}toJSON(){let e={itemSize:this.itemSize,type:this.array.constructor.name,array:Array.from(this.array),normalized:this.normalized};return this.name!==""&&(e.name=this.name),this.usage!==Ic&&(e.usage=this.usage),e}};var No=class extends un{constructor(e,t,i){super(new Uint16Array(e),t,i)}};var Lo=class extends un{constructor(e,t,i){super(new Uint32Array(e),t,i)}};var Ot=class extends un{constructor(e,t,i){super(new Float32Array(e),t,i)}},$x=0,kn=new dt,vh=new Wt,xs=new D,Dn=new hi,vo=new hi,$t=new D,Ft=class n extends li{constructor(){super(),this.isBufferGeometry=!0,Object.defineProperty(this,"id",{value:$x++}),this.uuid=Ii(),this.name="",this.type="BufferGeometry",this.index=null,this.indirect=null,this.attributes={},this.morphAttributes={},this.morphTargetsRelative=!1,this.groups=[],this.boundingBox=null,this.boundingSphere=null,this.drawRange={start:0,count:1/0},this.userData={}}getIndex(){return this.index}setIndex(e){return Array.isArray(e)?this.index=new(jh(e)?Lo:No)(e,1):this.index=e,this}setIndirect(e){return this.indirect=e,this}getIndirect(){return this.indirect}getAttribute(e){return this.attributes[e]}setAttribute(e,t){return this.attributes[e]=t,this}deleteAttribute(e){return delete this.attributes[e],this}hasAttribute(e){return this.attributes[e]!==void 0}addGroup(e,t,i=0){this.groups.push({start:e,count:t,materialIndex:i})}clearGroups(){this.groups=[]}setDrawRange(e,t){this.drawRange.start=e,this.drawRange.count=t}applyMatrix4(e){let t=this.attributes.position;t!==void 0&&(t.applyMatrix4(e),t.needsUpdate=!0);let i=this.attributes.normal;if(i!==void 0){let s=new ze().getNormalMatrix(e);i.applyNormalMatrix(s),i.needsUpdate=!0}let r=this.attributes.tangent;return r!==void 0&&(r.transformDirection(e),r.needsUpdate=!0),this.boundingBox!==null&&this.computeBoundingBox(),this.boundingSphere!==null&&this.computeBoundingSphere(),this}applyQuaternion(e){return kn.makeRotationFromQuaternion(e),this.applyMatrix4(kn),this}rotateX(e){return kn.makeRotationX(e),this.applyMatrix4(kn),this}rotateY(e){return kn.makeRotationY(e),this.applyMatrix4(kn),this}rotateZ(e){return kn.makeRotationZ(e),this.applyMatrix4(kn),this}translate(e,t,i){return kn.makeTranslation(e,t,i),this.applyMatrix4(kn),this}scale(e,t,i){return kn.makeScale(e,t,i),this.applyMatrix4(kn),this}lookAt(e){return vh.lookAt(e),vh.updateMatrix(),this.applyMatrix4(vh.matrix),this}center(){return this.computeBoundingBox(),this.boundingBox.getCenter(xs).negate(),this.translate(xs.x,xs.y,xs.z),this}setFromPoints(e){let t=this.getAttribute("position");if(t===void 0){let i=[];for(let r=0,s=e.length;r<s;r++){let o=e[r];i.push(o.x,o.y,o.z||0)}this.setAttribute("position",new Ot(i,3))}else{let i=Math.min(e.length,t.count);for(let r=0;r<i;r++){let s=e[r];t.setXYZ(r,s.x,s.y,s.z||0)}e.length>t.count&&console.warn("THREE.BufferGeometry: Buffer size too small for points data. Use .dispose() and create a new geometry."),t.needsUpdate=!0}return this}computeBoundingBox(){this.boundingBox===null&&(this.boundingBox=new hi);let e=this.attributes.position,t=this.morphAttributes.position;if(e&&e.isGLBufferAttribute){console.error("THREE.BufferGeometry.computeBoundingBox(): GLBufferAttribute requires a manual bounding box.",this),this.boundingBox.set(new D(-1/0,-1/0,-1/0),new D(1/0,1/0,1/0));return}if(e!==void 0){if(this.boundingBox.setFromBufferAttribute(e),t)for(let i=0,r=t.length;i<r;i++){let s=t[i];Dn.setFromBufferAttribute(s),this.morphTargetsRelative?($t.addVectors(this.boundingBox.min,Dn.min),this.boundingBox.expandByPoint($t),$t.addVectors(this.boundingBox.max,Dn.max),this.boundingBox.expandByPoint($t)):(this.boundingBox.expandByPoint(Dn.min),this.boundingBox.expandByPoint(Dn.max))}}else this.boundingBox.makeEmpty();(isNaN(this.boundingBox.min.x)||isNaN(this.boundingBox.min.y)||isNaN(this.boundingBox.min.z))&&console.error('THREE.BufferGeometry.computeBoundingBox(): Computed min/max have NaN values. The "position" attribute is likely to have NaN values.',this)}computeBoundingSphere(){this.boundingSphere===null&&(this.boundingSphere=new di);let e=this.attributes.position,t=this.morphAttributes.position;if(e&&e.isGLBufferAttribute){console.error("THREE.BufferGeometry.computeBoundingSphere(): GLBufferAttribute requires a manual bounding sphere.",this),this.boundingSphere.set(new D,1/0);return}if(e){let i=this.boundingSphere.center;if(Dn.setFromBufferAttribute(e),t)for(let s=0,o=t.length;s<o;s++){let a=t[s];vo.setFromBufferAttribute(a),this.morphTargetsRelative?($t.addVectors(Dn.min,vo.min),Dn.expandByPoint($t),$t.addVectors(Dn.max,vo.max),Dn.expandByPoint($t)):(Dn.expandByPoint(vo.min),Dn.expandByPoint(vo.max))}Dn.getCenter(i);let r=0;for(let s=0,o=e.count;s<o;s++)$t.fromBufferAttribute(e,s),r=Math.max(r,i.distanceToSquared($t));if(t)for(let s=0,o=t.length;s<o;s++){let a=t[s],c=this.morphTargetsRelative;for(let l=0,u=a.count;l<u;l++)$t.fromBufferAttribute(a,l),c&&(xs.fromBufferAttribute(e,l),$t.add(xs)),r=Math.max(r,i.distanceToSquared($t))}this.boundingSphere.radius=Math.sqrt(r),isNaN(this.boundingSphere.radius)&&console.error('THREE.BufferGeometry.computeBoundingSphere(): Computed radius is NaN. The "position" attribute is likely to have NaN values.',this)}}computeTangents(){let e=this.index,t=this.attributes;if(e===null||t.position===void 0||t.normal===void 0||t.uv===void 0){console.error("THREE.BufferGeometry: .computeTangents() failed. Missing required attributes (index, position, normal or uv)");return}let i=t.position,r=t.normal,s=t.uv;this.hasAttribute("tangent")===!1&&this.setAttribute("tangent",new un(new Float32Array(4*i.count),4));let o=this.getAttribute("tangent"),a=[],c=[];for(let N=0;N<i.count;N++)a[N]=new D,c[N]=new D;let l=new D,u=new D,d=new D,f=new Re,p=new Re,_=new Re,g=new D,m=new D;function h(N,S,E){l.fromBufferAttribute(i,N),u.fromBufferAttribute(i,S),d.fromBufferAttribute(i,E),f.fromBufferAttribute(s,N),p.fromBufferAttribute(s,S),_.fromBufferAttribute(s,E),u.sub(l),d.sub(l),p.sub(f),_.sub(f);let P=1/(p.x*_.y-_.x*p.y);isFinite(P)&&(g.copy(u).multiplyScalar(_.y).addScaledVector(d,-p.y).multiplyScalar(P),m.copy(d).multiplyScalar(p.x).addScaledVector(u,-_.x).multiplyScalar(P),a[N].add(g),a[S].add(g),a[E].add(g),c[N].add(m),c[S].add(m),c[E].add(m))}let y=this.groups;y.length===0&&(y=[{start:0,count:e.count}]);for(let N=0,S=y.length;N<S;++N){let E=y[N],P=E.start,F=E.count;for(let z=P,G=P+F;z<G;z+=3)h(e.getX(z+0),e.getX(z+1),e.getX(z+2))}let x=new D,v=new D,w=new D,A=new D;function C(N){w.fromBufferAttribute(r,N),A.copy(w);let S=a[N];x.copy(S),x.sub(w.multiplyScalar(w.dot(S))).normalize(),v.crossVectors(A,S);let P=v.dot(c[N])<0?-1:1;o.setXYZW(N,x.x,x.y,x.z,P)}for(let N=0,S=y.length;N<S;++N){let E=y[N],P=E.start,F=E.count;for(let z=P,G=P+F;z<G;z+=3)C(e.getX(z+0)),C(e.getX(z+1)),C(e.getX(z+2))}}computeVertexNormals(){let e=this.index,t=this.getAttribute("position");if(t!==void 0){let i=this.getAttribute("normal");if(i===void 0)i=new un(new Float32Array(t.count*3),3),this.setAttribute("normal",i);else for(let f=0,p=i.count;f<p;f++)i.setXYZ(f,0,0,0);let r=new D,s=new D,o=new D,a=new D,c=new D,l=new D,u=new D,d=new D;if(e)for(let f=0,p=e.count;f<p;f+=3){let _=e.getX(f+0),g=e.getX(f+1),m=e.getX(f+2);r.fromBufferAttribute(t,_),s.fromBufferAttribute(t,g),o.fromBufferAttribute(t,m),u.subVectors(o,s),d.subVectors(r,s),u.cross(d),a.fromBufferAttribute(i,_),c.fromBufferAttribute(i,g),l.fromBufferAttribute(i,m),a.add(u),c.add(u),l.add(u),i.setXYZ(_,a.x,a.y,a.z),i.setXYZ(g,c.x,c.y,c.z),i.setXYZ(m,l.x,l.y,l.z)}else for(let f=0,p=t.count;f<p;f+=3)r.fromBufferAttribute(t,f+0),s.fromBufferAttribute(t,f+1),o.fromBufferAttribute(t,f+2),u.subVectors(o,s),d.subVectors(r,s),u.cross(d),i.setXYZ(f+0,u.x,u.y,u.z),i.setXYZ(f+1,u.x,u.y,u.z),i.setXYZ(f+2,u.x,u.y,u.z);this.normalizeNormals(),i.needsUpdate=!0}}normalizeNormals(){let e=this.attributes.normal;for(let t=0,i=e.count;t<i;t++)$t.fromBufferAttribute(e,t),$t.normalize(),e.setXYZ(t,$t.x,$t.y,$t.z)}toNonIndexed(){function e(a,c){let l=a.array,u=a.itemSize,d=a.normalized,f=new l.constructor(c.length*u),p=0,_=0;for(let g=0,m=c.length;g<m;g++){a.isInterleavedBufferAttribute?p=c[g]*a.data.stride+a.offset:p=c[g]*u;for(let h=0;h<u;h++)f[_++]=l[p++]}return new un(f,u,d)}if(this.index===null)return console.warn("THREE.BufferGeometry.toNonIndexed(): BufferGeometry is already non-indexed."),this;let t=new n,i=this.index.array,r=this.attributes;for(let a in r){let c=r[a],l=e(c,i);t.setAttribute(a,l)}let s=this.morphAttributes;for(let a in s){let c=[],l=s[a];for(let u=0,d=l.length;u<d;u++){let f=l[u],p=e(f,i);c.push(p)}t.morphAttributes[a]=c}t.morphTargetsRelative=this.morphTargetsRelative;let o=this.groups;for(let a=0,c=o.length;a<c;a++){let l=o[a];t.addGroup(l.start,l.count,l.materialIndex)}return t}toJSON(){let e={metadata:{version:4.7,type:"BufferGeometry",generator:"BufferGeometry.toJSON"}};if(e.uuid=this.uuid,e.type=this.type,this.name!==""&&(e.name=this.name),Object.keys(this.userData).length>0&&(e.userData=this.userData),this.parameters!==void 0){let c=this.parameters;for(let l in c)c[l]!==void 0&&(e[l]=c[l]);return e}e.data={attributes:{}};let t=this.index;t!==null&&(e.data.index={type:t.array.constructor.name,array:Array.prototype.slice.call(t.array)});let i=this.attributes;for(let c in i){let l=i[c];e.data.attributes[c]=l.toJSON(e.data)}let r={},s=!1;for(let c in this.morphAttributes){let l=this.morphAttributes[c],u=[];for(let d=0,f=l.length;d<f;d++){let p=l[d];u.push(p.toJSON(e.data))}u.length>0&&(r[c]=u,s=!0)}s&&(e.data.morphAttributes=r,e.data.morphTargetsRelative=this.morphTargetsRelative);let o=this.groups;o.length>0&&(e.data.groups=JSON.parse(JSON.stringify(o)));let a=this.boundingSphere;return a!==null&&(e.data.boundingSphere=a.toJSON()),e}clone(){return new this.constructor().copy(this)}copy(e){this.index=null,this.attributes={},this.morphAttributes={},this.groups=[],this.boundingBox=null,this.boundingSphere=null;let t={};this.name=e.name;let i=e.index;i!==null&&this.setIndex(i.clone());let r=e.attributes;for(let l in r){let u=r[l];this.setAttribute(l,u.clone(t))}let s=e.morphAttributes;for(let l in s){let u=[],d=s[l];for(let f=0,p=d.length;f<p;f++)u.push(d[f].clone(t));this.morphAttributes[l]=u}this.morphTargetsRelative=e.morphTargetsRelative;let o=e.groups;for(let l=0,u=o.length;l<u;l++){let d=o[l];this.addGroup(d.start,d.count,d.materialIndex)}let a=e.boundingBox;a!==null&&(this.boundingBox=a.clone());let c=e.boundingSphere;return c!==null&&(this.boundingSphere=c.clone()),this.drawRange.start=e.drawRange.start,this.drawRange.count=e.drawRange.count,this.userData=e.userData,this}dispose(){this.dispatchEvent({type:"dispose"})}},cm=new dt,Pr=new Li,cc=new di,lm=new D,lc=new D,uc=new D,hc=new D,xh=new D,dc=new D,um=new D,fc=new D,qt=class extends Wt{constructor(e=new Ft,t=new zn){super(),this.isMesh=!0,this.type="Mesh",this.geometry=e,this.material=t,this.morphTargetDictionary=void 0,this.morphTargetInfluences=void 0,this.count=1,this.updateMorphTargets()}copy(e,t){return super.copy(e,t),e.morphTargetInfluences!==void 0&&(this.morphTargetInfluences=e.morphTargetInfluences.slice()),e.morphTargetDictionary!==void 0&&(this.morphTargetDictionary=Object.assign({},e.morphTargetDictionary)),this.material=Array.isArray(e.material)?e.material.slice():e.material,this.geometry=e.geometry,this}updateMorphTargets(){let t=this.geometry.morphAttributes,i=Object.keys(t);if(i.length>0){let r=t[i[0]];if(r!==void 0){this.morphTargetInfluences=[],this.morphTargetDictionary={};for(let s=0,o=r.length;s<o;s++){let a=r[s].name||String(s);this.morphTargetInfluences.push(0),this.morphTargetDictionary[a]=s}}}}getVertexPosition(e,t){let i=this.geometry,r=i.attributes.position,s=i.morphAttributes.position,o=i.morphTargetsRelative;t.fromBufferAttribute(r,e);let a=this.morphTargetInfluences;if(s&&a){dc.set(0,0,0);for(let c=0,l=s.length;c<l;c++){let u=a[c],d=s[c];u!==0&&(xh.fromBufferAttribute(d,e),o?dc.addScaledVector(xh,u):dc.addScaledVector(xh.sub(t),u))}t.add(dc)}return t}raycast(e,t){let i=this.geometry,r=this.material,s=this.matrixWorld;r!==void 0&&(i.boundingSphere===null&&i.computeBoundingSphere(),cc.copy(i.boundingSphere),cc.applyMatrix4(s),Pr.copy(e.ray).recast(e.near),!(cc.containsPoint(Pr.origin)===!1&&(Pr.intersectSphere(cc,lm)===null||Pr.origin.distanceToSquared(lm)>(e.far-e.near)**2))&&(cm.copy(s).invert(),Pr.copy(e.ray).applyMatrix4(cm),!(i.boundingBox!==null&&Pr.intersectsBox(i.boundingBox)===!1)&&this._computeIntersections(e,t,Pr)))}_computeIntersections(e,t,i){let r,s=this.geometry,o=this.material,a=s.index,c=s.attributes.position,l=s.attributes.uv,u=s.attributes.uv1,d=s.attributes.normal,f=s.groups,p=s.drawRange;if(a!==null)if(Array.isArray(o))for(let _=0,g=f.length;_<g;_++){let m=f[_],h=o[m.materialIndex],y=Math.max(m.start,p.start),x=Math.min(a.count,Math.min(m.start+m.count,p.start+p.count));for(let v=y,w=x;v<w;v+=3){let A=a.getX(v),C=a.getX(v+1),N=a.getX(v+2);r=pc(this,h,e,i,l,u,d,A,C,N),r&&(r.faceIndex=Math.floor(v/3),r.face.materialIndex=m.materialIndex,t.push(r))}}else{let _=Math.max(0,p.start),g=Math.min(a.count,p.start+p.count);for(let m=_,h=g;m<h;m+=3){let y=a.getX(m),x=a.getX(m+1),v=a.getX(m+2);r=pc(this,o,e,i,l,u,d,y,x,v),r&&(r.faceIndex=Math.floor(m/3),t.push(r))}}else if(c!==void 0)if(Array.isArray(o))for(let _=0,g=f.length;_<g;_++){let m=f[_],h=o[m.materialIndex],y=Math.max(m.start,p.start),x=Math.min(c.count,Math.min(m.start+m.count,p.start+p.count));for(let v=y,w=x;v<w;v+=3){let A=v,C=v+1,N=v+2;r=pc(this,h,e,i,l,u,d,A,C,N),r&&(r.faceIndex=Math.floor(v/3),r.face.materialIndex=m.materialIndex,t.push(r))}}else{let _=Math.max(0,p.start),g=Math.min(c.count,p.start+p.count);for(let m=_,h=g;m<h;m+=3){let y=m,x=m+1,v=m+2;r=pc(this,o,e,i,l,u,d,y,x,v),r&&(r.faceIndex=Math.floor(m/3),t.push(r))}}}};function Hx(n,e,t,i,r,s,o,a){let c;if(e.side===hn?c=i.intersectTriangle(o,s,r,!0,a):c=i.intersectTriangle(r,s,o,e.side===Ni,a),c===null)return null;fc.copy(a),fc.applyMatrix4(n.matrixWorld);let l=t.ray.origin.distanceTo(fc);return l<t.near||l>t.far?null:{distance:l,point:fc.clone(),object:n}}function pc(n,e,t,i,r,s,o,a,c,l){n.getVertexPosition(a,lc),n.getVertexPosition(c,uc),n.getVertexPosition(l,hc);let u=Hx(n,e,t,i,lc,uc,hc,um);if(u){let d=new D;Ci.getBarycoord(um,lc,uc,hc,d),r&&(u.uv=Ci.getInterpolatedAttribute(r,a,c,l,d,new Re)),s&&(u.uv1=Ci.getInterpolatedAttribute(s,a,c,l,d,new Re)),o&&(u.normal=Ci.getInterpolatedAttribute(o,a,c,l,d,new D),u.normal.dot(i.direction)>0&&u.normal.multiplyScalar(-1));let f={a,b:c,c:l,normal:new D,materialIndex:0};Ci.getNormal(lc,uc,hc,f.normal),u.face=f,u.barycoord=d}return u}var ir=class n extends Ft{constructor(e=1,t=1,i=1,r=1,s=1,o=1){super(),this.type="BoxGeometry",this.parameters={width:e,height:t,depth:i,widthSegments:r,heightSegments:s,depthSegments:o};let a=this;r=Math.floor(r),s=Math.floor(s),o=Math.floor(o);let c=[],l=[],u=[],d=[],f=0,p=0;_("z","y","x",-1,-1,i,t,e,o,s,0),_("z","y","x",1,-1,i,t,-e,o,s,1),_("x","z","y",1,1,e,i,t,r,o,2),_("x","z","y",1,-1,e,i,-t,r,o,3),_("x","y","z",1,-1,e,t,i,r,s,4),_("x","y","z",-1,-1,e,t,-i,r,s,5),this.setIndex(c),this.setAttribute("position",new Ot(l,3)),this.setAttribute("normal",new Ot(u,3)),this.setAttribute("uv",new Ot(d,2));function _(g,m,h,y,x,v,w,A,C,N,S){let E=v/C,P=w/N,F=v/2,z=w/2,G=A/2,j=C+1,W=N+1,ie=0,V=0,ae=new D;for(let he=0;he<W;he++){let Te=he*P-z;for(let Ke=0;Ke<j;Ke++){let yt=Ke*E-F;ae[g]=yt*y,ae[m]=Te*x,ae[h]=G,l.push(ae.x,ae.y,ae.z),ae[g]=0,ae[m]=0,ae[h]=A>0?1:-1,u.push(ae.x,ae.y,ae.z),d.push(Ke/C),d.push(1-he/N),ie+=1}}for(let he=0;he<N;he++)for(let Te=0;Te<C;Te++){let Ke=f+Te+j*he,yt=f+Te+j*(he+1),wt=f+(Te+1)+j*(he+1),at=f+(Te+1)+j*he;c.push(Ke,yt,at),c.push(yt,wt,at),V+=6}a.addGroup(p,V,S),p+=V,f+=ie}}copy(e){return super.copy(e),this.parameters=Object.assign({},e.parameters),this}static fromJSON(e){return new n(e.width,e.height,e.depth,e.widthSegments,e.heightSegments,e.depthSegments)}};function Vr(n){let e={};for(let t in n){e[t]={};for(let i in n[t]){let r=n[t][i];r&&(r.isColor||r.isMatrix3||r.isMatrix4||r.isVector2||r.isVector3||r.isVector4||r.isTexture||r.isQuaternion)?r.isRenderTargetTexture?(console.warn("UniformsUtils: Textures of render targets cannot be cloned via cloneUniforms() or mergeUniforms()."),e[t][i]=null):e[t][i]=r.clone():Array.isArray(r)?e[t][i]=r.slice():e[t][i]=r}}return e}function en(n){let e={};for(let t=0;t<n.length;t++){let i=Vr(n[t]);for(let r in i)e[r]=i[r]}return e}function Gx(n){let e=[];for(let t=0;t<n.length;t++)e.push(n[t].clone());return e}function Yh(n){let e=n.getRenderTarget();return e===null?n.outputColorSpace:e.isXRRenderTarget===!0?e.texture.colorSpace:rt.workingColorSpace}var pg={clone:Vr,merge:en},Wx=`void main() {
	gl_Position = projectionMatrix * modelViewMatrix * vec4( position, 1.0 );
}`,qx=`void main() {
	gl_FragColor = vec4( 1.0, 0.0, 0.0, 1.0 );
}`,ei=class extends pi{constructor(e){super(),this.isShaderMaterial=!0,this.type="ShaderMaterial",this.defines={},this.uniforms={},this.uniformsGroups=[],this.vertexShader=Wx,this.fragmentShader=qx,this.linewidth=1,this.wireframe=!1,this.wireframeLinewidth=1,this.fog=!1,this.lights=!1,this.clipping=!1,this.forceSinglePass=!0,this.extensions={clipCullDistance:!1,multiDraw:!1},this.defaultAttributeValues={color:[1,1,1],uv:[0,0],uv1:[0,0]},this.index0AttributeName=void 0,this.uniformsNeedUpdate=!1,this.glslVersion=null,e!==void 0&&this.setValues(e)}copy(e){return super.copy(e),this.fragmentShader=e.fragmentShader,this.vertexShader=e.vertexShader,this.uniforms=Vr(e.uniforms),this.uniformsGroups=Gx(e.uniformsGroups),this.defines=Object.assign({},e.defines),this.wireframe=e.wireframe,this.wireframeLinewidth=e.wireframeLinewidth,this.fog=e.fog,this.lights=e.lights,this.clipping=e.clipping,this.extensions=Object.assign({},e.extensions),this.glslVersion=e.glslVersion,this}toJSON(e){let t=super.toJSON(e);t.glslVersion=this.glslVersion,t.uniforms={};for(let r in this.uniforms){let o=this.uniforms[r].value;o&&o.isTexture?t.uniforms[r]={type:"t",value:o.toJSON(e).uuid}:o&&o.isColor?t.uniforms[r]={type:"c",value:o.getHex()}:o&&o.isVector2?t.uniforms[r]={type:"v2",value:o.toArray()}:o&&o.isVector3?t.uniforms[r]={type:"v3",value:o.toArray()}:o&&o.isVector4?t.uniforms[r]={type:"v4",value:o.toArray()}:o&&o.isMatrix3?t.uniforms[r]={type:"m3",value:o.toArray()}:o&&o.isMatrix4?t.uniforms[r]={type:"m4",value:o.toArray()}:t.uniforms[r]={value:o}}Object.keys(this.defines).length>0&&(t.defines=this.defines),t.vertexShader=this.vertexShader,t.fragmentShader=this.fragmentShader,t.lights=this.lights,t.clipping=this.clipping;let i={};for(let r in this.extensions)this.extensions[r]===!0&&(i[r]=!0);return Object.keys(i).length>0&&(t.extensions=i),t}},Uo=class extends Wt{constructor(){super(),this.isCamera=!0,this.type="Camera",this.matrixWorldInverse=new dt,this.projectionMatrix=new dt,this.projectionMatrixInverse=new dt,this.coordinateSystem=Jn,this._reversedDepth=!1}get reversedDepth(){return this._reversedDepth}copy(e,t){return super.copy(e,t),this.matrixWorldInverse.copy(e.matrixWorldInverse),this.projectionMatrix.copy(e.projectionMatrix),this.projectionMatrixInverse.copy(e.projectionMatrixInverse),this.coordinateSystem=e.coordinateSystem,this}getWorldDirection(e){return super.getWorldDirection(e).negate()}updateMatrixWorld(e){super.updateMatrixWorld(e),this.matrixWorldInverse.copy(this.matrixWorld).invert()}updateWorldMatrix(e,t){super.updateWorldMatrix(e,t),this.matrixWorldInverse.copy(this.matrixWorld).invert()}clone(){return new this.constructor().copy(this)}},er=new D,hm=new Re,dm=new Re,Gt=class extends Uo{constructor(e=50,t=1,i=.1,r=2e3){super(),this.isPerspectiveCamera=!0,this.type="PerspectiveCamera",this.fov=e,this.zoom=1,this.near=i,this.far=r,this.focus=10,this.aspect=t,this.view=null,this.filmGauge=35,this.filmOffset=0,this.updateProjectionMatrix()}copy(e,t){return super.copy(e,t),this.fov=e.fov,this.zoom=e.zoom,this.near=e.near,this.far=e.far,this.focus=e.focus,this.aspect=e.aspect,this.view=e.view===null?null:Object.assign({},e.view),this.filmGauge=e.filmGauge,this.filmOffset=e.filmOffset,this}setFocalLength(e){let t=.5*this.getFilmHeight()/e;this.fov=Ps*2*Math.atan(t),this.updateProjectionMatrix()}getFocalLength(){let e=Math.tan(To*.5*this.fov);return .5*this.getFilmHeight()/e}getEffectiveFOV(){return Ps*2*Math.atan(Math.tan(To*.5*this.fov)/this.zoom)}getFilmWidth(){return this.filmGauge*Math.min(this.aspect,1)}getFilmHeight(){return this.filmGauge/Math.max(this.aspect,1)}getViewBounds(e,t,i){er.set(-1,-1,.5).applyMatrix4(this.projectionMatrixInverse),t.set(er.x,er.y).multiplyScalar(-e/er.z),er.set(1,1,.5).applyMatrix4(this.projectionMatrixInverse),i.set(er.x,er.y).multiplyScalar(-e/er.z)}getViewSize(e,t){return this.getViewBounds(e,hm,dm),t.subVectors(dm,hm)}setViewOffset(e,t,i,r,s,o){this.aspect=e/t,this.view===null&&(this.view={enabled:!0,fullWidth:1,fullHeight:1,offsetX:0,offsetY:0,width:1,height:1}),this.view.enabled=!0,this.view.fullWidth=e,this.view.fullHeight=t,this.view.offsetX=i,this.view.offsetY=r,this.view.width=s,this.view.height=o,this.updateProjectionMatrix()}clearViewOffset(){this.view!==null&&(this.view.enabled=!1),this.updateProjectionMatrix()}updateProjectionMatrix(){let e=this.near,t=e*Math.tan(To*.5*this.fov)/this.zoom,i=2*t,r=this.aspect*i,s=-.5*r,o=this.view;if(this.view!==null&&this.view.enabled){let c=o.fullWidth,l=o.fullHeight;s+=o.offsetX*r/c,t-=o.offsetY*i/l,r*=o.width/c,i*=o.height/l}let a=this.filmOffset;a!==0&&(s+=e*a/this.getFilmWidth()),this.projectionMatrix.makePerspective(s,s+r,t,t-i,e,this.far,this.coordinateSystem,this.reversedDepth),this.projectionMatrixInverse.copy(this.projectionMatrix).invert()}toJSON(e){let t=super.toJSON(e);return t.object.fov=this.fov,t.object.zoom=this.zoom,t.object.near=this.near,t.object.far=this.far,t.object.focus=this.focus,t.object.aspect=this.aspect,this.view!==null&&(t.object.view=Object.assign({},this.view)),t.object.filmGauge=this.filmGauge,t.object.filmOffset=this.filmOffset,t}},bs=-90,Ss=1,Uc=class extends Wt{constructor(e,t,i){super(),this.type="CubeCamera",this.renderTarget=i,this.coordinateSystem=null,this.activeMipmapLevel=0;let r=new Gt(bs,Ss,e,t);r.layers=this.layers,this.add(r);let s=new Gt(bs,Ss,e,t);s.layers=this.layers,this.add(s);let o=new Gt(bs,Ss,e,t);o.layers=this.layers,this.add(o);let a=new Gt(bs,Ss,e,t);a.layers=this.layers,this.add(a);let c=new Gt(bs,Ss,e,t);c.layers=this.layers,this.add(c);let l=new Gt(bs,Ss,e,t);l.layers=this.layers,this.add(l)}updateCoordinateSystem(){let e=this.coordinateSystem,t=this.children.concat(),[i,r,s,o,a,c]=t;for(let l of t)this.remove(l);if(e===Jn)i.up.set(0,1,0),i.lookAt(1,0,0),r.up.set(0,1,0),r.lookAt(-1,0,0),s.up.set(0,0,-1),s.lookAt(0,1,0),o.up.set(0,0,1),o.lookAt(0,-1,0),a.up.set(0,1,0),a.lookAt(0,0,1),c.up.set(0,1,0),c.lookAt(0,0,-1);else if(e===Po)i.up.set(0,-1,0),i.lookAt(-1,0,0),r.up.set(0,-1,0),r.lookAt(1,0,0),s.up.set(0,0,1),s.lookAt(0,1,0),o.up.set(0,0,-1),o.lookAt(0,-1,0),a.up.set(0,-1,0),a.lookAt(0,0,1),c.up.set(0,-1,0),c.lookAt(0,0,-1);else throw new Error("THREE.CubeCamera.updateCoordinateSystem(): Invalid coordinate system: "+e);for(let l of t)this.add(l),l.updateMatrixWorld()}update(e,t){this.parent===null&&this.updateMatrixWorld();let{renderTarget:i,activeMipmapLevel:r}=this;this.coordinateSystem!==e.coordinateSystem&&(this.coordinateSystem=e.coordinateSystem,this.updateCoordinateSystem());let[s,o,a,c,l,u]=this.children,d=e.getRenderTarget(),f=e.getActiveCubeFace(),p=e.getActiveMipmapLevel(),_=e.xr.enabled;e.xr.enabled=!1;let g=i.texture.generateMipmaps;i.texture.generateMipmaps=!1,e.setRenderTarget(i,0,r),e.render(t,s),e.setRenderTarget(i,1,r),e.render(t,o),e.setRenderTarget(i,2,r),e.render(t,a),e.setRenderTarget(i,3,r),e.render(t,c),e.setRenderTarget(i,4,r),e.render(t,l),i.texture.generateMipmaps=g,e.setRenderTarget(i,5,r),e.render(t,u),e.setRenderTarget(d,f,p),e.xr.enabled=_,i.texture.needsPMREMUpdate=!0}},Oo=class extends vn{constructor(e=[],t=Br,i,r,s,o,a,c,l,u){super(e,t,i,r,s,o,a,c,l,u),this.isCubeTexture=!0,this.flipY=!1}get images(){return this.image}set images(e){this.image=e}},Oc=class extends ui{constructor(e=1,t={}){super(e,e,t),this.isWebGLCubeRenderTarget=!0;let i={width:e,height:e,depth:1},r=[i,i,i,i,i,i];this.texture=new Oo(r),this._setTextureOptions(t),this.texture.isRenderTargetTexture=!0}fromEquirectangularTexture(e,t){this.texture.type=t.type,this.texture.colorSpace=t.colorSpace,this.texture.generateMipmaps=t.generateMipmaps,this.texture.minFilter=t.minFilter,this.texture.magFilter=t.magFilter;let i={uniforms:{tEquirect:{value:null}},vertexShader:`

				varying vec3 vWorldDirection;

				vec3 transformDirection( in vec3 dir, in mat4 matrix ) {

					return normalize( ( matrix * vec4( dir, 0.0 ) ).xyz );

				}

				void main() {

					vWorldDirection = transformDirection( position, modelMatrix );

					#include <begin_vertex>
					#include <project_vertex>

				}
			`,fragmentShader:`

				uniform sampler2D tEquirect;

				varying vec3 vWorldDirection;

				#include <common>

				void main() {

					vec3 direction = normalize( vWorldDirection );

					vec2 sampleUV = equirectUv( direction );

					gl_FragColor = texture2D( tEquirect, sampleUV );

				}
			`},r=new ir(5,5,5),s=new ei({name:"CubemapFromEquirect",uniforms:Vr(i.uniforms),vertexShader:i.vertexShader,fragmentShader:i.fragmentShader,side:hn,blending:Oi});s.uniforms.tEquirect.value=t;let o=new qt(r,s),a=t.minFilter;return t.minFilter===cr&&(t.minFilter=Qn),new Uc(1,10,this).update(e,o),t.minFilter=a,o.geometry.dispose(),o.material.dispose(),this}clear(e,t=!0,i=!0,r=!0){let s=e.getRenderTarget();for(let o=0;o<6;o++)e.setRenderTarget(this,o),e.clear(t,i,r);e.setRenderTarget(s)}},Pi=class extends Wt{constructor(){super(),this.isGroup=!0,this.type="Group"}},Xx={type:"move"},Ls=class{constructor(){this._targetRay=null,this._grip=null,this._hand=null}getHandSpace(){return this._hand===null&&(this._hand=new Pi,this._hand.matrixAutoUpdate=!1,this._hand.visible=!1,this._hand.joints={},this._hand.inputState={pinching:!1}),this._hand}getTargetRaySpace(){return this._targetRay===null&&(this._targetRay=new Pi,this._targetRay.matrixAutoUpdate=!1,this._targetRay.visible=!1,this._targetRay.hasLinearVelocity=!1,this._targetRay.linearVelocity=new D,this._targetRay.hasAngularVelocity=!1,this._targetRay.angularVelocity=new D),this._targetRay}getGripSpace(){return this._grip===null&&(this._grip=new Pi,this._grip.matrixAutoUpdate=!1,this._grip.visible=!1,this._grip.hasLinearVelocity=!1,this._grip.linearVelocity=new D,this._grip.hasAngularVelocity=!1,this._grip.angularVelocity=new D),this._grip}dispatchEvent(e){return this._targetRay!==null&&this._targetRay.dispatchEvent(e),this._grip!==null&&this._grip.dispatchEvent(e),this._hand!==null&&this._hand.dispatchEvent(e),this}connect(e){if(e&&e.hand){let t=this._hand;if(t)for(let i of e.hand.values())this._getHandJoint(t,i)}return this.dispatchEvent({type:"connected",data:e}),this}disconnect(e){return this.dispatchEvent({type:"disconnected",data:e}),this._targetRay!==null&&(this._targetRay.visible=!1),this._grip!==null&&(this._grip.visible=!1),this._hand!==null&&(this._hand.visible=!1),this}update(e,t,i){let r=null,s=null,o=null,a=this._targetRay,c=this._grip,l=this._hand;if(e&&t.session.visibilityState!=="visible-blurred"){if(l&&e.hand){o=!0;for(let g of e.hand.values()){let m=t.getJointPose(g,i),h=this._getHandJoint(l,g);m!==null&&(h.matrix.fromArray(m.transform.matrix),h.matrix.decompose(h.position,h.rotation,h.scale),h.matrixWorldNeedsUpdate=!0,h.jointRadius=m.radius),h.visible=m!==null}let u=l.joints["index-finger-tip"],d=l.joints["thumb-tip"],f=u.position.distanceTo(d.position),p=.02,_=.005;l.inputState.pinching&&f>p+_?(l.inputState.pinching=!1,this.dispatchEvent({type:"pinchend",handedness:e.handedness,target:this})):!l.inputState.pinching&&f<=p-_&&(l.inputState.pinching=!0,this.dispatchEvent({type:"pinchstart",handedness:e.handedness,target:this}))}else c!==null&&e.gripSpace&&(s=t.getPose(e.gripSpace,i),s!==null&&(c.matrix.fromArray(s.transform.matrix),c.matrix.decompose(c.position,c.rotation,c.scale),c.matrixWorldNeedsUpdate=!0,s.linearVelocity?(c.hasLinearVelocity=!0,c.linearVelocity.copy(s.linearVelocity)):c.hasLinearVelocity=!1,s.angularVelocity?(c.hasAngularVelocity=!0,c.angularVelocity.copy(s.angularVelocity)):c.hasAngularVelocity=!1));a!==null&&(r=t.getPose(e.targetRaySpace,i),r===null&&s!==null&&(r=s),r!==null&&(a.matrix.fromArray(r.transform.matrix),a.matrix.decompose(a.position,a.rotation,a.scale),a.matrixWorldNeedsUpdate=!0,r.linearVelocity?(a.hasLinearVelocity=!0,a.linearVelocity.copy(r.linearVelocity)):a.hasLinearVelocity=!1,r.angularVelocity?(a.hasAngularVelocity=!0,a.angularVelocity.copy(r.angularVelocity)):a.hasAngularVelocity=!1,this.dispatchEvent(Xx)))}return a!==null&&(a.visible=r!==null),c!==null&&(c.visible=s!==null),l!==null&&(l.visible=o!==null),this}_getHandJoint(e,t){if(e.joints[t.jointName]===void 0){let i=new Pi;i.matrixAutoUpdate=!1,i.visible=!1,e.joints[t.jointName]=i,e.add(i)}return e.joints[t.jointName]}};var Fo=class extends Wt{constructor(){super(),this.isScene=!0,this.type="Scene",this.background=null,this.environment=null,this.fog=null,this.backgroundBlurriness=0,this.backgroundIntensity=1,this.backgroundRotation=new fi,this.environmentIntensity=1,this.environmentRotation=new fi,this.overrideMaterial=null,typeof __THREE_DEVTOOLS__<"u"&&__THREE_DEVTOOLS__.dispatchEvent(new CustomEvent("observe",{detail:this}))}copy(e,t){return super.copy(e,t),e.background!==null&&(this.background=e.background.clone()),e.environment!==null&&(this.environment=e.environment.clone()),e.fog!==null&&(this.fog=e.fog.clone()),this.backgroundBlurriness=e.backgroundBlurriness,this.backgroundIntensity=e.backgroundIntensity,this.backgroundRotation.copy(e.backgroundRotation),this.environmentIntensity=e.environmentIntensity,this.environmentRotation.copy(e.environmentRotation),e.overrideMaterial!==null&&(this.overrideMaterial=e.overrideMaterial.clone()),this.matrixAutoUpdate=e.matrixAutoUpdate,this}toJSON(e){let t=super.toJSON(e);return this.fog!==null&&(t.object.fog=this.fog.toJSON()),this.backgroundBlurriness>0&&(t.object.backgroundBlurriness=this.backgroundBlurriness),this.backgroundIntensity!==1&&(t.object.backgroundIntensity=this.backgroundIntensity),t.object.backgroundRotation=this.backgroundRotation.toArray(),this.environmentIntensity!==1&&(t.object.environmentIntensity=this.environmentIntensity),t.object.environmentRotation=this.environmentRotation.toArray(),t}},Fc=class{constructor(e,t){this.isInterleavedBuffer=!0,this.array=e,this.stride=t,this.count=e!==void 0?e.length/t:0,this.usage=Ic,this.updateRanges=[],this.version=0,this.uuid=Ii()}onUploadCallback(){}set needsUpdate(e){e===!0&&this.version++}setUsage(e){return this.usage=e,this}addUpdateRange(e,t){this.updateRanges.push({start:e,count:t})}clearUpdateRanges(){this.updateRanges.length=0}copy(e){return this.array=new e.array.constructor(e.array),this.count=e.count,this.stride=e.stride,this.usage=e.usage,this}copyAt(e,t,i){e*=this.stride,i*=t.stride;for(let r=0,s=this.stride;r<s;r++)this.array[e+r]=t.array[i+r];return this}set(e,t=0){return this.array.set(e,t),this}clone(e){e.arrayBuffers===void 0&&(e.arrayBuffers={}),this.array.buffer._uuid===void 0&&(this.array.buffer._uuid=Ii()),e.arrayBuffers[this.array.buffer._uuid]===void 0&&(e.arrayBuffers[this.array.buffer._uuid]=this.array.slice(0).buffer);let t=new this.array.constructor(e.arrayBuffers[this.array.buffer._uuid]),i=new this.constructor(t,this.stride);return i.setUsage(this.usage),i}onUpload(e){return this.onUploadCallback=e,this}toJSON(e){return e.arrayBuffers===void 0&&(e.arrayBuffers={}),this.array.buffer._uuid===void 0&&(this.array.buffer._uuid=Ii()),e.arrayBuffers[this.array.buffer._uuid]===void 0&&(e.arrayBuffers[this.array.buffer._uuid]=Array.from(new Uint32Array(this.array.buffer))),{uuid:this.uuid,buffer:this.array.buffer._uuid,type:this.array.constructor.name,stride:this.stride}}},ln=new D,ko=class n{constructor(e,t,i,r=!1){this.isInterleavedBufferAttribute=!0,this.name="",this.data=e,this.itemSize=t,this.offset=i,this.normalized=r}get count(){return this.data.count}get array(){return this.data.array}set needsUpdate(e){this.data.needsUpdate=e}applyMatrix4(e){for(let t=0,i=this.data.count;t<i;t++)ln.fromBufferAttribute(this,t),ln.applyMatrix4(e),this.setXYZ(t,ln.x,ln.y,ln.z);return this}applyNormalMatrix(e){for(let t=0,i=this.count;t<i;t++)ln.fromBufferAttribute(this,t),ln.applyNormalMatrix(e),this.setXYZ(t,ln.x,ln.y,ln.z);return this}transformDirection(e){for(let t=0,i=this.count;t<i;t++)ln.fromBufferAttribute(this,t),ln.transformDirection(e),this.setXYZ(t,ln.x,ln.y,ln.z);return this}getComponent(e,t){let i=this.array[e*this.data.stride+this.offset+t];return this.normalized&&(i=Kn(i,this.array)),i}setComponent(e,t,i){return this.normalized&&(i=ut(i,this.array)),this.data.array[e*this.data.stride+this.offset+t]=i,this}setX(e,t){return this.normalized&&(t=ut(t,this.array)),this.data.array[e*this.data.stride+this.offset]=t,this}setY(e,t){return this.normalized&&(t=ut(t,this.array)),this.data.array[e*this.data.stride+this.offset+1]=t,this}setZ(e,t){return this.normalized&&(t=ut(t,this.array)),this.data.array[e*this.data.stride+this.offset+2]=t,this}setW(e,t){return this.normalized&&(t=ut(t,this.array)),this.data.array[e*this.data.stride+this.offset+3]=t,this}getX(e){let t=this.data.array[e*this.data.stride+this.offset];return this.normalized&&(t=Kn(t,this.array)),t}getY(e){let t=this.data.array[e*this.data.stride+this.offset+1];return this.normalized&&(t=Kn(t,this.array)),t}getZ(e){let t=this.data.array[e*this.data.stride+this.offset+2];return this.normalized&&(t=Kn(t,this.array)),t}getW(e){let t=this.data.array[e*this.data.stride+this.offset+3];return this.normalized&&(t=Kn(t,this.array)),t}setXY(e,t,i){return e=e*this.data.stride+this.offset,this.normalized&&(t=ut(t,this.array),i=ut(i,this.array)),this.data.array[e+0]=t,this.data.array[e+1]=i,this}setXYZ(e,t,i,r){return e=e*this.data.stride+this.offset,this.normalized&&(t=ut(t,this.array),i=ut(i,this.array),r=ut(r,this.array)),this.data.array[e+0]=t,this.data.array[e+1]=i,this.data.array[e+2]=r,this}setXYZW(e,t,i,r,s){return e=e*this.data.stride+this.offset,this.normalized&&(t=ut(t,this.array),i=ut(i,this.array),r=ut(r,this.array),s=ut(s,this.array)),this.data.array[e+0]=t,this.data.array[e+1]=i,this.data.array[e+2]=r,this.data.array[e+3]=s,this}clone(e){if(e===void 0){console.log("THREE.InterleavedBufferAttribute.clone(): Cloning an interleaved buffer attribute will de-interleave buffer data.");let t=[];for(let i=0;i<this.count;i++){let r=i*this.data.stride+this.offset;for(let s=0;s<this.itemSize;s++)t.push(this.data.array[r+s])}return new un(new this.array.constructor(t),this.itemSize,this.normalized)}else return e.interleavedBuffers===void 0&&(e.interleavedBuffers={}),e.interleavedBuffers[this.data.uuid]===void 0&&(e.interleavedBuffers[this.data.uuid]=this.data.clone(e)),new n(e.interleavedBuffers[this.data.uuid],this.itemSize,this.offset,this.normalized)}toJSON(e){if(e===void 0){console.log("THREE.InterleavedBufferAttribute.toJSON(): Serializing an interleaved buffer attribute will de-interleave buffer data.");let t=[];for(let i=0;i<this.count;i++){let r=i*this.data.stride+this.offset;for(let s=0;s<this.itemSize;s++)t.push(this.data.array[r+s])}return{itemSize:this.itemSize,type:this.array.constructor.name,array:t,normalized:this.normalized}}else return e.interleavedBuffers===void 0&&(e.interleavedBuffers={}),e.interleavedBuffers[this.data.uuid]===void 0&&(e.interleavedBuffers[this.data.uuid]=this.data.toJSON(e)),{isInterleavedBufferAttribute:!0,itemSize:this.itemSize,data:this.data.uuid,offset:this.offset,normalized:this.normalized}}},Us=class extends pi{constructor(e){super(),this.isSpriteMaterial=!0,this.type="SpriteMaterial",this.color=new Je(16777215),this.map=null,this.alphaMap=null,this.rotation=0,this.sizeAttenuation=!0,this.transparent=!0,this.fog=!0,this.setValues(e)}copy(e){return super.copy(e),this.color.copy(e.color),this.map=e.map,this.alphaMap=e.alphaMap,this.rotation=e.rotation,this.sizeAttenuation=e.sizeAttenuation,this.fog=e.fog,this}},Ms,xo=new D,Es=new D,ws=new D,Ts=new Re,bo=new Re,mg=new dt,mc=new D,So=new D,gc=new D,fm=new Re,bh=new Re,pm=new Re,Bo=class extends Wt{constructor(e=new Us){if(super(),this.isSprite=!0,this.type="Sprite",Ms===void 0){Ms=new Ft;let t=new Float32Array([-.5,-.5,0,0,0,.5,-.5,0,1,0,.5,.5,0,1,1,-.5,.5,0,0,1]),i=new Fc(t,5);Ms.setIndex([0,1,2,0,2,3]),Ms.setAttribute("position",new ko(i,3,0,!1)),Ms.setAttribute("uv",new ko(i,2,3,!1))}this.geometry=Ms,this.material=e,this.center=new Re(.5,.5),this.count=1}raycast(e,t){e.camera===null&&console.error('THREE.Sprite: "Raycaster.camera" needs to be set in order to raycast against sprites.'),Es.setFromMatrixScale(this.matrixWorld),mg.copy(e.camera.matrixWorld),this.modelViewMatrix.multiplyMatrices(e.camera.matrixWorldInverse,this.matrixWorld),ws.setFromMatrixPosition(this.modelViewMatrix),e.camera.isPerspectiveCamera&&this.material.sizeAttenuation===!1&&Es.multiplyScalar(-ws.z);let i=this.material.rotation,r,s;i!==0&&(s=Math.cos(i),r=Math.sin(i));let o=this.center;_c(mc.set(-.5,-.5,0),ws,o,Es,r,s),_c(So.set(.5,-.5,0),ws,o,Es,r,s),_c(gc.set(.5,.5,0),ws,o,Es,r,s),fm.set(0,0),bh.set(1,0),pm.set(1,1);let a=e.ray.intersectTriangle(mc,So,gc,!1,xo);if(a===null&&(_c(So.set(-.5,.5,0),ws,o,Es,r,s),bh.set(0,1),a=e.ray.intersectTriangle(mc,gc,So,!1,xo),a===null))return;let c=e.ray.origin.distanceTo(xo);c<e.near||c>e.far||t.push({distance:c,point:xo.clone(),uv:Ci.getInterpolation(xo,mc,So,gc,fm,bh,pm,new Re),face:null,object:this})}copy(e,t){return super.copy(e,t),e.center!==void 0&&this.center.copy(e.center),this.material=e.material,this}};function _c(n,e,t,i,r,s){Ts.subVectors(n,t).addScalar(.5).multiply(i),r!==void 0?(bo.x=s*Ts.x-r*Ts.y,bo.y=r*Ts.x+s*Ts.y):bo.copy(Ts),n.copy(e),n.x+=bo.x,n.y+=bo.y,n.applyMatrix4(mg)}var kc=class extends vn{constructor(e=null,t=1,i=1,r,s,o,a,c,l=_n,u=_n,d,f){super(null,o,a,c,l,u,r,s,d,f),this.isDataTexture=!0,this.image={data:e,width:t,height:i},this.generateMipmaps=!1,this.flipY=!1,this.unpackAlignment=1}};var zo=class extends un{constructor(e,t,i,r=1){super(e,t,i),this.isInstancedBufferAttribute=!0,this.meshPerAttribute=r}copy(e){return super.copy(e),this.meshPerAttribute=e.meshPerAttribute,this}toJSON(){let e=super.toJSON();return e.meshPerAttribute=this.meshPerAttribute,e.isInstancedBufferAttribute=!0,e}},As=new dt,mm=new dt,yc=[],gm=new hi,jx=new dt,Mo=new qt,Eo=new di,Vo=class extends qt{constructor(e,t,i){super(e,t),this.isInstancedMesh=!0,this.instanceMatrix=new zo(new Float32Array(i*16),16),this.instanceColor=null,this.morphTexture=null,this.count=i,this.boundingBox=null,this.boundingSphere=null;for(let r=0;r<i;r++)this.setMatrixAt(r,jx)}computeBoundingBox(){let e=this.geometry,t=this.count;this.boundingBox===null&&(this.boundingBox=new hi),e.boundingBox===null&&e.computeBoundingBox(),this.boundingBox.makeEmpty();for(let i=0;i<t;i++)this.getMatrixAt(i,As),gm.copy(e.boundingBox).applyMatrix4(As),this.boundingBox.union(gm)}computeBoundingSphere(){let e=this.geometry,t=this.count;this.boundingSphere===null&&(this.boundingSphere=new di),e.boundingSphere===null&&e.computeBoundingSphere(),this.boundingSphere.makeEmpty();for(let i=0;i<t;i++)this.getMatrixAt(i,As),Eo.copy(e.boundingSphere).applyMatrix4(As),this.boundingSphere.union(Eo)}copy(e,t){return super.copy(e,t),this.instanceMatrix.copy(e.instanceMatrix),e.morphTexture!==null&&(this.morphTexture=e.morphTexture.clone()),e.instanceColor!==null&&(this.instanceColor=e.instanceColor.clone()),this.count=e.count,e.boundingBox!==null&&(this.boundingBox=e.boundingBox.clone()),e.boundingSphere!==null&&(this.boundingSphere=e.boundingSphere.clone()),this}getColorAt(e,t){t.fromArray(this.instanceColor.array,e*3)}getMatrixAt(e,t){t.fromArray(this.instanceMatrix.array,e*16)}getMorphAt(e,t){let i=t.morphTargetInfluences,r=this.morphTexture.source.data.data,s=i.length+1,o=e*s+1;for(let a=0;a<i.length;a++)i[a]=r[o+a]}raycast(e,t){let i=this.matrixWorld,r=this.count;if(Mo.geometry=this.geometry,Mo.material=this.material,Mo.material!==void 0&&(this.boundingSphere===null&&this.computeBoundingSphere(),Eo.copy(this.boundingSphere),Eo.applyMatrix4(i),e.ray.intersectsSphere(Eo)!==!1))for(let s=0;s<r;s++){this.getMatrixAt(s,As),mm.multiplyMatrices(i,As),Mo.matrixWorld=mm,Mo.raycast(e,yc);for(let o=0,a=yc.length;o<a;o++){let c=yc[o];c.instanceId=s,c.object=this,t.push(c)}yc.length=0}}setColorAt(e,t){this.instanceColor===null&&(this.instanceColor=new zo(new Float32Array(this.instanceMatrix.count*3).fill(1),3)),t.toArray(this.instanceColor.array,e*3)}setMatrixAt(e,t){t.toArray(this.instanceMatrix.array,e*16)}setMorphAt(e,t){let i=t.morphTargetInfluences,r=i.length+1;this.morphTexture===null&&(this.morphTexture=new kc(new Float32Array(r*this.count),r,this.count,pl,ti));let s=this.morphTexture.source.data.data,o=0;for(let l=0;l<i.length;l++)o+=i[l];let a=this.geometry.morphTargetsRelative?1:1-o,c=r*e;s[c]=a,s.set(i,c+1)}updateMorphTargets(){}dispose(){this.dispatchEvent({type:"dispose"}),this.morphTexture!==null&&(this.morphTexture.dispose(),this.morphTexture=null)}},Sh=new D,Yx=new D,Zx=new ze,Bn=class{constructor(e=new D(1,0,0),t=0){this.isPlane=!0,this.normal=e,this.constant=t}set(e,t){return this.normal.copy(e),this.constant=t,this}setComponents(e,t,i,r){return this.normal.set(e,t,i),this.constant=r,this}setFromNormalAndCoplanarPoint(e,t){return this.normal.copy(e),this.constant=-t.dot(this.normal),this}setFromCoplanarPoints(e,t,i){let r=Sh.subVectors(i,t).cross(Yx.subVectors(e,t)).normalize();return this.setFromNormalAndCoplanarPoint(r,e),this}copy(e){return this.normal.copy(e.normal),this.constant=e.constant,this}normalize(){let e=1/this.normal.length();return this.normal.multiplyScalar(e),this.constant*=e,this}negate(){return this.constant*=-1,this.normal.negate(),this}distanceToPoint(e){return this.normal.dot(e)+this.constant}distanceToSphere(e){return this.distanceToPoint(e.center)-e.radius}projectPoint(e,t){return t.copy(e).addScaledVector(this.normal,-this.distanceToPoint(e))}intersectLine(e,t){let i=e.delta(Sh),r=this.normal.dot(i);if(r===0)return this.distanceToPoint(e.start)===0?t.copy(e.start):null;let s=-(e.start.dot(this.normal)+this.constant)/r;return s<0||s>1?null:t.copy(e.start).addScaledVector(i,s)}intersectsLine(e){let t=this.distanceToPoint(e.start),i=this.distanceToPoint(e.end);return t<0&&i>0||i<0&&t>0}intersectsBox(e){return e.intersectsPlane(this)}intersectsSphere(e){return e.intersectsPlane(this)}coplanarPoint(e){return e.copy(this.normal).multiplyScalar(-this.constant)}applyMatrix4(e,t){let i=t||Zx.getNormalMatrix(e),r=this.coplanarPoint(Sh).applyMatrix4(e),s=this.normal.applyMatrix3(i).normalize();return this.constant=-r.dot(s),this}translate(e){return this.constant-=e.dot(this.normal),this}equals(e){return e.normal.equals(this.normal)&&e.constant===this.constant}clone(){return new this.constructor().copy(this)}},Ir=new di,Kx=new Re(.5,.5),vc=new D,$o=class{constructor(e=new Bn,t=new Bn,i=new Bn,r=new Bn,s=new Bn,o=new Bn){this.planes=[e,t,i,r,s,o]}set(e,t,i,r,s,o){let a=this.planes;return a[0].copy(e),a[1].copy(t),a[2].copy(i),a[3].copy(r),a[4].copy(s),a[5].copy(o),this}copy(e){let t=this.planes;for(let i=0;i<6;i++)t[i].copy(e.planes[i]);return this}setFromProjectionMatrix(e,t=Jn,i=!1){let r=this.planes,s=e.elements,o=s[0],a=s[1],c=s[2],l=s[3],u=s[4],d=s[5],f=s[6],p=s[7],_=s[8],g=s[9],m=s[10],h=s[11],y=s[12],x=s[13],v=s[14],w=s[15];if(r[0].setComponents(l-o,p-u,h-_,w-y).normalize(),r[1].setComponents(l+o,p+u,h+_,w+y).normalize(),r[2].setComponents(l+a,p+d,h+g,w+x).normalize(),r[3].setComponents(l-a,p-d,h-g,w-x).normalize(),i)r[4].setComponents(c,f,m,v).normalize(),r[5].setComponents(l-c,p-f,h-m,w-v).normalize();else if(r[4].setComponents(l-c,p-f,h-m,w-v).normalize(),t===Jn)r[5].setComponents(l+c,p+f,h+m,w+v).normalize();else if(t===Po)r[5].setComponents(c,f,m,v).normalize();else throw new Error("THREE.Frustum.setFromProjectionMatrix(): Invalid coordinate system: "+t);return this}intersectsObject(e){if(e.boundingSphere!==void 0)e.boundingSphere===null&&e.computeBoundingSphere(),Ir.copy(e.boundingSphere).applyMatrix4(e.matrixWorld);else{let t=e.geometry;t.boundingSphere===null&&t.computeBoundingSphere(),Ir.copy(t.boundingSphere).applyMatrix4(e.matrixWorld)}return this.intersectsSphere(Ir)}intersectsSprite(e){Ir.center.set(0,0,0);let t=Kx.distanceTo(e.center);return Ir.radius=.7071067811865476+t,Ir.applyMatrix4(e.matrixWorld),this.intersectsSphere(Ir)}intersectsSphere(e){let t=this.planes,i=e.center,r=-e.radius;for(let s=0;s<6;s++)if(t[s].distanceToPoint(i)<r)return!1;return!0}intersectsBox(e){let t=this.planes;for(let i=0;i<6;i++){let r=t[i];if(vc.x=r.normal.x>0?e.max.x:e.min.x,vc.y=r.normal.y>0?e.max.y:e.min.y,vc.z=r.normal.z>0?e.max.z:e.min.z,r.distanceToPoint(vc)<0)return!1}return!0}containsPoint(e){let t=this.planes;for(let i=0;i<6;i++)if(t[i].distanceToPoint(e)<0)return!1;return!0}clone(){return new this.constructor().copy(this)}};var Ui=class extends pi{constructor(e){super(),this.isLineBasicMaterial=!0,this.type="LineBasicMaterial",this.color=new Je(16777215),this.map=null,this.linewidth=1,this.linecap="round",this.linejoin="round",this.fog=!0,this.setValues(e)}copy(e){return super.copy(e),this.color.copy(e.color),this.map=e.map,this.linewidth=e.linewidth,this.linecap=e.linecap,this.linejoin=e.linejoin,this.fog=e.fog,this}},Bc=new D,zc=new D,_m=new dt,wo=new Li,xc=new di,Mh=new D,ym=new D,Or=class extends Wt{constructor(e=new Ft,t=new Ui){super(),this.isLine=!0,this.type="Line",this.geometry=e,this.material=t,this.morphTargetDictionary=void 0,this.morphTargetInfluences=void 0,this.updateMorphTargets()}copy(e,t){return super.copy(e,t),this.material=Array.isArray(e.material)?e.material.slice():e.material,this.geometry=e.geometry,this}computeLineDistances(){let e=this.geometry;if(e.index===null){let t=e.attributes.position,i=[0];for(let r=1,s=t.count;r<s;r++)Bc.fromBufferAttribute(t,r-1),zc.fromBufferAttribute(t,r),i[r]=i[r-1],i[r]+=Bc.distanceTo(zc);e.setAttribute("lineDistance",new Ot(i,1))}else console.warn("THREE.Line.computeLineDistances(): Computation only possible with non-indexed BufferGeometry.");return this}raycast(e,t){let i=this.geometry,r=this.matrixWorld,s=e.params.Line.threshold,o=i.drawRange;if(i.boundingSphere===null&&i.computeBoundingSphere(),xc.copy(i.boundingSphere),xc.applyMatrix4(r),xc.radius+=s,e.ray.intersectsSphere(xc)===!1)return;_m.copy(r).invert(),wo.copy(e.ray).applyMatrix4(_m);let a=s/((this.scale.x+this.scale.y+this.scale.z)/3),c=a*a,l=this.isLineSegments?2:1,u=i.index,f=i.attributes.position;if(u!==null){let p=Math.max(0,o.start),_=Math.min(u.count,o.start+o.count);for(let g=p,m=_-1;g<m;g+=l){let h=u.getX(g),y=u.getX(g+1),x=bc(this,e,wo,c,h,y,g);x&&t.push(x)}if(this.isLineLoop){let g=u.getX(_-1),m=u.getX(p),h=bc(this,e,wo,c,g,m,_-1);h&&t.push(h)}}else{let p=Math.max(0,o.start),_=Math.min(f.count,o.start+o.count);for(let g=p,m=_-1;g<m;g+=l){let h=bc(this,e,wo,c,g,g+1,g);h&&t.push(h)}if(this.isLineLoop){let g=bc(this,e,wo,c,_-1,p,_-1);g&&t.push(g)}}}updateMorphTargets(){let t=this.geometry.morphAttributes,i=Object.keys(t);if(i.length>0){let r=t[i[0]];if(r!==void 0){this.morphTargetInfluences=[],this.morphTargetDictionary={};for(let s=0,o=r.length;s<o;s++){let a=r[s].name||String(s);this.morphTargetInfluences.push(0),this.morphTargetDictionary[a]=s}}}}};function bc(n,e,t,i,r,s,o){let a=n.geometry.attributes.position;if(Bc.fromBufferAttribute(a,r),zc.fromBufferAttribute(a,s),t.distanceSqToSegment(Bc,zc,Mh,ym)>i)return;Mh.applyMatrix4(n.matrixWorld);let l=e.ray.origin.distanceTo(Mh);if(!(l<e.near||l>e.far))return{distance:l,point:ym.clone().applyMatrix4(n.matrixWorld),index:o,face:null,faceIndex:null,barycoord:null,object:n}}var Ho=class extends Or{constructor(e,t){super(e,t),this.isLineLoop=!0,this.type="LineLoop"}},Os=class extends pi{constructor(e){super(),this.isPointsMaterial=!0,this.type="PointsMaterial",this.color=new Je(16777215),this.map=null,this.alphaMap=null,this.size=1,this.sizeAttenuation=!0,this.fog=!0,this.setValues(e)}copy(e){return super.copy(e),this.color.copy(e.color),this.map=e.map,this.alphaMap=e.alphaMap,this.size=e.size,this.sizeAttenuation=e.sizeAttenuation,this.fog=e.fog,this}},vm=new dt,Rh=new Li,Sc=new di,Mc=new D,Go=class extends Wt{constructor(e=new Ft,t=new Os){super(),this.isPoints=!0,this.type="Points",this.geometry=e,this.material=t,this.morphTargetDictionary=void 0,this.morphTargetInfluences=void 0,this.updateMorphTargets()}copy(e,t){return super.copy(e,t),this.material=Array.isArray(e.material)?e.material.slice():e.material,this.geometry=e.geometry,this}raycast(e,t){let i=this.geometry,r=this.matrixWorld,s=e.params.Points.threshold,o=i.drawRange;if(i.boundingSphere===null&&i.computeBoundingSphere(),Sc.copy(i.boundingSphere),Sc.applyMatrix4(r),Sc.radius+=s,e.ray.intersectsSphere(Sc)===!1)return;vm.copy(r).invert(),Rh.copy(e.ray).applyMatrix4(vm);let a=s/((this.scale.x+this.scale.y+this.scale.z)/3),c=a*a,l=i.index,d=i.attributes.position;if(l!==null){let f=Math.max(0,o.start),p=Math.min(l.count,o.start+o.count);for(let _=f,g=p;_<g;_++){let m=l.getX(_);Mc.fromBufferAttribute(d,m),xm(Mc,m,c,r,e,t,this)}}else{let f=Math.max(0,o.start),p=Math.min(d.count,o.start+o.count);for(let _=f,g=p;_<g;_++)Mc.fromBufferAttribute(d,_),xm(Mc,_,c,r,e,t,this)}}updateMorphTargets(){let t=this.geometry.morphAttributes,i=Object.keys(t);if(i.length>0){let r=t[i[0]];if(r!==void 0){this.morphTargetInfluences=[],this.morphTargetDictionary={};for(let s=0,o=r.length;s<o;s++){let a=r[s].name||String(s);this.morphTargetInfluences.push(0),this.morphTargetDictionary[a]=s}}}}};function xm(n,e,t,i,r,s,o){let a=Rh.distanceSqToPoint(n);if(a<t){let c=new D;Rh.closestPointToPoint(n,c),c.applyMatrix4(i);let l=r.ray.origin.distanceTo(c);if(l<r.near||l>r.far)return;s.push({distance:l,distanceToRay:Math.sqrt(a),point:c,index:e,face:null,faceIndex:null,barycoord:null,object:o})}}var Wo=class extends vn{constructor(e,t,i=lr,r,s,o,a=_n,c=_n,l,u=Cs,d=1){if(u!==Cs&&u!==Vs)throw new Error("DepthTexture format must be either THREE.DepthFormat or THREE.DepthStencilFormat");let f={width:e,height:t,depth:d};super(f,r,s,o,a,c,u,i,l),this.isDepthTexture=!0,this.flipY=!1,this.generateMipmaps=!1,this.compareFunction=null}copy(e){return super.copy(e),this.source=new Ds(Object.assign({},e.image)),this.compareFunction=e.compareFunction,this}toJSON(e){let t=super.toJSON(e);return this.compareFunction!==null&&(t.compareFunction=this.compareFunction),t}},qo=class extends vn{constructor(e=null){super(),this.sourceTexture=e,this.isExternalTexture=!0}copy(e){return super.copy(e),this.sourceTexture=e.sourceTexture,this}};var Vc=class n extends Ft{constructor(e=[],t=[],i=1,r=0){super(),this.type="PolyhedronGeometry",this.parameters={vertices:e,indices:t,radius:i,detail:r};let s=[],o=[];a(r),l(i),u(),this.setAttribute("position",new Ot(s,3)),this.setAttribute("normal",new Ot(s.slice(),3)),this.setAttribute("uv",new Ot(o,2)),r===0?this.computeVertexNormals():this.normalizeNormals();function a(y){let x=new D,v=new D,w=new D;for(let A=0;A<t.length;A+=3)p(t[A+0],x),p(t[A+1],v),p(t[A+2],w),c(x,v,w,y)}function c(y,x,v,w){let A=w+1,C=[];for(let N=0;N<=A;N++){C[N]=[];let S=y.clone().lerp(v,N/A),E=x.clone().lerp(v,N/A),P=A-N;for(let F=0;F<=P;F++)F===0&&N===A?C[N][F]=S:C[N][F]=S.clone().lerp(E,F/P)}for(let N=0;N<A;N++)for(let S=0;S<2*(A-N)-1;S++){let E=Math.floor(S/2);S%2===0?(f(C[N][E+1]),f(C[N+1][E]),f(C[N][E])):(f(C[N][E+1]),f(C[N+1][E+1]),f(C[N+1][E]))}}function l(y){let x=new D;for(let v=0;v<s.length;v+=3)x.x=s[v+0],x.y=s[v+1],x.z=s[v+2],x.normalize().multiplyScalar(y),s[v+0]=x.x,s[v+1]=x.y,s[v+2]=x.z}function u(){let y=new D;for(let x=0;x<s.length;x+=3){y.x=s[x+0],y.y=s[x+1],y.z=s[x+2];let v=m(y)/2/Math.PI+.5,w=h(y)/Math.PI+.5;o.push(v,1-w)}_(),d()}function d(){for(let y=0;y<o.length;y+=6){let x=o[y+0],v=o[y+2],w=o[y+4],A=Math.max(x,v,w),C=Math.min(x,v,w);A>.9&&C<.1&&(x<.2&&(o[y+0]+=1),v<.2&&(o[y+2]+=1),w<.2&&(o[y+4]+=1))}}function f(y){s.push(y.x,y.y,y.z)}function p(y,x){let v=y*3;x.x=e[v+0],x.y=e[v+1],x.z=e[v+2]}function _(){let y=new D,x=new D,v=new D,w=new D,A=new Re,C=new Re,N=new Re;for(let S=0,E=0;S<s.length;S+=9,E+=6){y.set(s[S+0],s[S+1],s[S+2]),x.set(s[S+3],s[S+4],s[S+5]),v.set(s[S+6],s[S+7],s[S+8]),A.set(o[E+0],o[E+1]),C.set(o[E+2],o[E+3]),N.set(o[E+4],o[E+5]),w.copy(y).add(x).add(v).divideScalar(3);let P=m(w);g(A,E+0,y,P),g(C,E+2,x,P),g(N,E+4,v,P)}}function g(y,x,v,w){w<0&&y.x===1&&(o[x]=y.x-1),v.x===0&&v.z===0&&(o[x]=w/2/Math.PI+.5)}function m(y){return Math.atan2(y.z,-y.x)}function h(y){return Math.atan2(-y.y,Math.sqrt(y.x*y.x+y.z*y.z))}}copy(e){return super.copy(e),this.parameters=Object.assign({},e.parameters),this}static fromJSON(e){return new n(e.vertices,e.indices,e.radius,e.details)}};var Xo=class n extends Vc{constructor(e=1,t=0){let i=[1,0,0,-1,0,0,0,1,0,0,-1,0,0,0,1,0,0,-1],r=[0,2,4,0,4,3,0,3,5,0,5,2,1,2,5,1,5,3,1,3,4,1,4,2];super(i,r,e,t),this.type="OctahedronGeometry",this.parameters={radius:e,detail:t}}static fromJSON(e){return new n(e.radius,e.detail)}},Fr=class n extends Ft{constructor(e=1,t=1,i=1,r=1){super(),this.type="PlaneGeometry",this.parameters={width:e,height:t,widthSegments:i,heightSegments:r};let s=e/2,o=t/2,a=Math.floor(i),c=Math.floor(r),l=a+1,u=c+1,d=e/a,f=t/c,p=[],_=[],g=[],m=[];for(let h=0;h<u;h++){let y=h*f-o;for(let x=0;x<l;x++){let v=x*d-s;_.push(v,-y,0),g.push(0,0,1),m.push(x/a),m.push(1-h/c)}}for(let h=0;h<c;h++)for(let y=0;y<a;y++){let x=y+l*h,v=y+l*(h+1),w=y+1+l*(h+1),A=y+1+l*h;p.push(x,v,A),p.push(v,w,A)}this.setIndex(p),this.setAttribute("position",new Ot(_,3)),this.setAttribute("normal",new Ot(g,3)),this.setAttribute("uv",new Ot(m,2))}copy(e){return super.copy(e),this.parameters=Object.assign({},e.parameters),this}static fromJSON(e){return new n(e.width,e.height,e.widthSegments,e.heightSegments)}};var jo=class n extends Ft{constructor(e=1,t=32,i=16,r=0,s=Math.PI*2,o=0,a=Math.PI){super(),this.type="SphereGeometry",this.parameters={radius:e,widthSegments:t,heightSegments:i,phiStart:r,phiLength:s,thetaStart:o,thetaLength:a},t=Math.max(3,Math.floor(t)),i=Math.max(2,Math.floor(i));let c=Math.min(o+a,Math.PI),l=0,u=[],d=new D,f=new D,p=[],_=[],g=[],m=[];for(let h=0;h<=i;h++){let y=[],x=h/i,v=0;h===0&&o===0?v=.5/t:h===i&&c===Math.PI&&(v=-.5/t);for(let w=0;w<=t;w++){let A=w/t;d.x=-e*Math.cos(r+A*s)*Math.sin(o+x*a),d.y=e*Math.cos(o+x*a),d.z=e*Math.sin(r+A*s)*Math.sin(o+x*a),_.push(d.x,d.y,d.z),f.copy(d).normalize(),g.push(f.x,f.y,f.z),m.push(A+v,1-x),y.push(l++)}u.push(y)}for(let h=0;h<i;h++)for(let y=0;y<t;y++){let x=u[h][y+1],v=u[h][y],w=u[h+1][y],A=u[h+1][y+1];(h!==0||o>0)&&p.push(x,v,A),(h!==i-1||c<Math.PI)&&p.push(v,w,A)}this.setIndex(p),this.setAttribute("position",new Ot(_,3)),this.setAttribute("normal",new Ot(g,3)),this.setAttribute("uv",new Ot(m,2))}copy(e){return super.copy(e),this.parameters=Object.assign({},e.parameters),this}static fromJSON(e){return new n(e.radius,e.widthSegments,e.heightSegments,e.phiStart,e.phiLength,e.thetaStart,e.thetaLength)}};var $c=class extends pi{constructor(e){super(),this.isMeshDepthMaterial=!0,this.type="MeshDepthMaterial",this.depthPacking=eg,this.map=null,this.alphaMap=null,this.displacementMap=null,this.displacementScale=1,this.displacementBias=0,this.wireframe=!1,this.wireframeLinewidth=1,this.setValues(e)}copy(e){return super.copy(e),this.depthPacking=e.depthPacking,this.map=e.map,this.alphaMap=e.alphaMap,this.displacementMap=e.displacementMap,this.displacementScale=e.displacementScale,this.displacementBias=e.displacementBias,this.wireframe=e.wireframe,this.wireframeLinewidth=e.wireframeLinewidth,this}},Hc=class extends pi{constructor(e){super(),this.isMeshDistanceMaterial=!0,this.type="MeshDistanceMaterial",this.map=null,this.alphaMap=null,this.displacementMap=null,this.displacementScale=1,this.displacementBias=0,this.setValues(e)}copy(e){return super.copy(e),this.map=e.map,this.alphaMap=e.alphaMap,this.displacementMap=e.displacementMap,this.displacementScale=e.displacementScale,this.displacementBias=e.displacementBias,this}};var Yo=class extends Ui{constructor(e){super(),this.isLineDashedMaterial=!0,this.type="LineDashedMaterial",this.scale=1,this.dashSize=3,this.gapSize=1,this.setValues(e)}copy(e){return super.copy(e),this.scale=e.scale,this.dashSize=e.dashSize,this.gapSize=e.gapSize,this}};function Ec(n,e){return!n||n.constructor===e?n:typeof e.BYTES_PER_ELEMENT=="number"?new e(n):Array.prototype.slice.call(n)}function Jx(n){return ArrayBuffer.isView(n)&&!(n instanceof DataView)}var kr=class{constructor(e,t,i,r){this.parameterPositions=e,this._cachedIndex=0,this.resultBuffer=r!==void 0?r:new t.constructor(i),this.sampleValues=t,this.valueSize=i,this.settings=null,this.DefaultSettings_={}}evaluate(e){let t=this.parameterPositions,i=this._cachedIndex,r=t[i],s=t[i-1];n:{e:{let o;t:{i:if(!(e<r)){for(let a=i+2;;){if(r===void 0){if(e<s)break i;return i=t.length,this._cachedIndex=i,this.copySampleValue_(i-1)}if(i===a)break;if(s=r,r=t[++i],e<r)break e}o=t.length;break t}if(!(e>=s)){let a=t[1];e<a&&(i=2,s=a);for(let c=i-2;;){if(s===void 0)return this._cachedIndex=0,this.copySampleValue_(0);if(i===c)break;if(r=s,s=t[--i-1],e>=s)break e}o=i,i=0;break t}break n}for(;i<o;){let a=i+o>>>1;e<t[a]?o=a:i=a+1}if(r=t[i],s=t[i-1],s===void 0)return this._cachedIndex=0,this.copySampleValue_(0);if(r===void 0)return i=t.length,this._cachedIndex=i,this.copySampleValue_(i-1)}this._cachedIndex=i,this.intervalChanged_(i,s,r)}return this.interpolate_(i,s,e,r)}getSettings_(){return this.settings||this.DefaultSettings_}copySampleValue_(e){let t=this.resultBuffer,i=this.sampleValues,r=this.valueSize,s=e*r;for(let o=0;o!==r;++o)t[o]=i[s+o];return t}interpolate_(){throw new Error("call to abstract method")}intervalChanged_(){}},Gc=class extends kr{constructor(e,t,i,r){super(e,t,i,r),this._weightPrev=-0,this._offsetPrev=-0,this._weightNext=-0,this._offsetNext=-0,this.DefaultSettings_={endingStart:Eh,endingEnd:Eh}}intervalChanged_(e,t,i){let r=this.parameterPositions,s=e-2,o=e+1,a=r[s],c=r[o];if(a===void 0)switch(this.getSettings_().endingStart){case wh:s=e,a=2*t-i;break;case Th:s=r.length-2,a=t+r[s]-r[s+1];break;default:s=e,a=i}if(c===void 0)switch(this.getSettings_().endingEnd){case wh:o=e,c=2*i-t;break;case Th:o=1,c=i+r[1]-r[0];break;default:o=e-1,c=t}let l=(i-t)*.5,u=this.valueSize;this._weightPrev=l/(t-a),this._weightNext=l/(c-i),this._offsetPrev=s*u,this._offsetNext=o*u}interpolate_(e,t,i,r){let s=this.resultBuffer,o=this.sampleValues,a=this.valueSize,c=e*a,l=c-a,u=this._offsetPrev,d=this._offsetNext,f=this._weightPrev,p=this._weightNext,_=(i-t)/(r-t),g=_*_,m=g*_,h=-f*m+2*f*g-f*_,y=(1+f)*m+(-1.5-2*f)*g+(-.5+f)*_+1,x=(-1-p)*m+(1.5+p)*g+.5*_,v=p*m-p*g;for(let w=0;w!==a;++w)s[w]=h*o[u+w]+y*o[l+w]+x*o[c+w]+v*o[d+w];return s}},Wc=class extends kr{constructor(e,t,i,r){super(e,t,i,r)}interpolate_(e,t,i,r){let s=this.resultBuffer,o=this.sampleValues,a=this.valueSize,c=e*a,l=c-a,u=(i-t)/(r-t),d=1-u;for(let f=0;f!==a;++f)s[f]=o[l+f]*d+o[c+f]*u;return s}},qc=class extends kr{constructor(e,t,i,r){super(e,t,i,r)}interpolate_(e){return this.copySampleValue_(e-1)}},Nn=class{constructor(e,t,i,r){if(e===void 0)throw new Error("THREE.KeyframeTrack: track name is undefined");if(t===void 0||t.length===0)throw new Error("THREE.KeyframeTrack: no keyframes in track named "+e);this.name=e,this.times=Ec(t,this.TimeBufferType),this.values=Ec(i,this.ValueBufferType),this.setInterpolation(r||this.DefaultInterpolation)}static toJSON(e){let t=e.constructor,i;if(t.toJSON!==this.toJSON)i=t.toJSON(e);else{i={name:e.name,times:Ec(e.times,Array),values:Ec(e.values,Array)};let r=e.getInterpolation();r!==e.DefaultInterpolation&&(i.interpolation=r)}return i.type=e.ValueTypeName,i}InterpolantFactoryMethodDiscrete(e){return new qc(this.times,this.values,this.getValueSize(),e)}InterpolantFactoryMethodLinear(e){return new Wc(this.times,this.values,this.getValueSize(),e)}InterpolantFactoryMethodSmooth(e){return new Gc(this.times,this.values,this.getValueSize(),e)}setInterpolation(e){let t;switch(e){case Ro:t=this.InterpolantFactoryMethodDiscrete;break;case Pc:t=this.InterpolantFactoryMethodLinear;break;case wc:t=this.InterpolantFactoryMethodSmooth;break}if(t===void 0){let i="unsupported interpolation for "+this.ValueTypeName+" keyframe track named "+this.name;if(this.createInterpolant===void 0)if(e!==this.DefaultInterpolation)this.setInterpolation(this.DefaultInterpolation);else throw new Error(i);return console.warn("THREE.KeyframeTrack:",i),this}return this.createInterpolant=t,this}getInterpolation(){switch(this.createInterpolant){case this.InterpolantFactoryMethodDiscrete:return Ro;case this.InterpolantFactoryMethodLinear:return Pc;case this.InterpolantFactoryMethodSmooth:return wc}}getValueSize(){return this.values.length/this.times.length}shift(e){if(e!==0){let t=this.times;for(let i=0,r=t.length;i!==r;++i)t[i]+=e}return this}scale(e){if(e!==1){let t=this.times;for(let i=0,r=t.length;i!==r;++i)t[i]*=e}return this}trim(e,t){let i=this.times,r=i.length,s=0,o=r-1;for(;s!==r&&i[s]<e;)++s;for(;o!==-1&&i[o]>t;)--o;if(++o,s!==0||o!==r){s>=o&&(o=Math.max(o,1),s=o-1);let a=this.getValueSize();this.times=i.slice(s,o),this.values=this.values.slice(s*a,o*a)}return this}validate(){let e=!0,t=this.getValueSize();t-Math.floor(t)!==0&&(console.error("THREE.KeyframeTrack: Invalid value size in track.",this),e=!1);let i=this.times,r=this.values,s=i.length;s===0&&(console.error("THREE.KeyframeTrack: Track is empty.",this),e=!1);let o=null;for(let a=0;a!==s;a++){let c=i[a];if(typeof c=="number"&&isNaN(c)){console.error("THREE.KeyframeTrack: Time is not a valid number.",this,a,c),e=!1;break}if(o!==null&&o>c){console.error("THREE.KeyframeTrack: Out of order keys.",this,a,c,o),e=!1;break}o=c}if(r!==void 0&&Jx(r))for(let a=0,c=r.length;a!==c;++a){let l=r[a];if(isNaN(l)){console.error("THREE.KeyframeTrack: Value is not a valid number.",this,a,l),e=!1;break}}return e}optimize(){let e=this.times.slice(),t=this.values.slice(),i=this.getValueSize(),r=this.getInterpolation()===wc,s=e.length-1,o=1;for(let a=1;a<s;++a){let c=!1,l=e[a],u=e[a+1];if(l!==u&&(a!==1||l!==e[0]))if(r)c=!0;else{let d=a*i,f=d-i,p=d+i;for(let _=0;_!==i;++_){let g=t[d+_];if(g!==t[f+_]||g!==t[p+_]){c=!0;break}}}if(c){if(a!==o){e[o]=e[a];let d=a*i,f=o*i;for(let p=0;p!==i;++p)t[f+p]=t[d+p]}++o}}if(s>0){e[o]=e[s];for(let a=s*i,c=o*i,l=0;l!==i;++l)t[c+l]=t[a+l];++o}return o!==e.length?(this.times=e.slice(0,o),this.values=t.slice(0,o*i)):(this.times=e,this.values=t),this}clone(){let e=this.times.slice(),t=this.values.slice(),i=this.constructor,r=new i(this.name,e,t);return r.createInterpolant=this.createInterpolant,r}};Nn.prototype.ValueTypeName="";Nn.prototype.TimeBufferType=Float32Array;Nn.prototype.ValueBufferType=Float32Array;Nn.prototype.DefaultInterpolation=Pc;var rr=class extends Nn{constructor(e,t,i){super(e,t,i)}};rr.prototype.ValueTypeName="bool";rr.prototype.ValueBufferType=Array;rr.prototype.DefaultInterpolation=Ro;rr.prototype.InterpolantFactoryMethodLinear=void 0;rr.prototype.InterpolantFactoryMethodSmooth=void 0;var Xc=class extends Nn{constructor(e,t,i,r){super(e,t,i,r)}};Xc.prototype.ValueTypeName="color";var jc=class extends Nn{constructor(e,t,i,r){super(e,t,i,r)}};jc.prototype.ValueTypeName="number";var Yc=class extends kr{constructor(e,t,i,r){super(e,t,i,r)}interpolate_(e,t,i,r){let s=this.resultBuffer,o=this.sampleValues,a=this.valueSize,c=(i-t)/(r-t),l=e*a;for(let u=l+a;l!==u;l+=4)yn.slerpFlat(s,0,o,l-a,o,l,c);return s}},Zo=class extends Nn{constructor(e,t,i,r){super(e,t,i,r)}InterpolantFactoryMethodLinear(e){return new Yc(this.times,this.values,this.getValueSize(),e)}};Zo.prototype.ValueTypeName="quaternion";Zo.prototype.InterpolantFactoryMethodSmooth=void 0;var sr=class extends Nn{constructor(e,t,i){super(e,t,i)}};sr.prototype.ValueTypeName="string";sr.prototype.ValueBufferType=Array;sr.prototype.DefaultInterpolation=Ro;sr.prototype.InterpolantFactoryMethodLinear=void 0;sr.prototype.InterpolantFactoryMethodSmooth=void 0;var Zc=class extends Nn{constructor(e,t,i,r){super(e,t,i,r)}};Zc.prototype.ValueTypeName="vector";var Kc=class{constructor(e,t,i){let r=this,s=!1,o=0,a=0,c,l=[];this.onStart=void 0,this.onLoad=e,this.onProgress=t,this.onError=i,this.abortController=new AbortController,this.itemStart=function(u){a++,s===!1&&r.onStart!==void 0&&r.onStart(u,o,a),s=!0},this.itemEnd=function(u){o++,r.onProgress!==void 0&&r.onProgress(u,o,a),o===a&&(s=!1,r.onLoad!==void 0&&r.onLoad())},this.itemError=function(u){r.onError!==void 0&&r.onError(u)},this.resolveURL=function(u){return c?c(u):u},this.setURLModifier=function(u){return c=u,this},this.addHandler=function(u,d){return l.push(u,d),this},this.removeHandler=function(u){let d=l.indexOf(u);return d!==-1&&l.splice(d,2),this},this.getHandler=function(u){for(let d=0,f=l.length;d<f;d+=2){let p=l[d],_=l[d+1];if(p.global&&(p.lastIndex=0),p.test(u))return _}return null},this.abort=function(){return this.abortController.abort(),this.abortController=new AbortController,this}}},gg=new Kc,Jc=class{constructor(e){this.manager=e!==void 0?e:gg,this.crossOrigin="anonymous",this.withCredentials=!1,this.path="",this.resourcePath="",this.requestHeader={}}load(){}loadAsync(e,t){let i=this;return new Promise(function(r,s){i.load(e,r,t,s)})}parse(){}setCrossOrigin(e){return this.crossOrigin=e,this}setWithCredentials(e){return this.withCredentials=e,this}setPath(e){return this.path=e,this}setResourcePath(e){return this.resourcePath=e,this}setRequestHeader(e){return this.requestHeader=e,this}abort(){return this}};Jc.DEFAULT_MATERIAL_NAME="__DEFAULT";var Qc=class extends Uo{constructor(e=-1,t=1,i=1,r=-1,s=.1,o=2e3){super(),this.isOrthographicCamera=!0,this.type="OrthographicCamera",this.zoom=1,this.view=null,this.left=e,this.right=t,this.top=i,this.bottom=r,this.near=s,this.far=o,this.updateProjectionMatrix()}copy(e,t){return super.copy(e,t),this.left=e.left,this.right=e.right,this.top=e.top,this.bottom=e.bottom,this.near=e.near,this.far=e.far,this.zoom=e.zoom,this.view=e.view===null?null:Object.assign({},e.view),this}setViewOffset(e,t,i,r,s,o){this.view===null&&(this.view={enabled:!0,fullWidth:1,fullHeight:1,offsetX:0,offsetY:0,width:1,height:1}),this.view.enabled=!0,this.view.fullWidth=e,this.view.fullHeight=t,this.view.offsetX=i,this.view.offsetY=r,this.view.width=s,this.view.height=o,this.updateProjectionMatrix()}clearViewOffset(){this.view!==null&&(this.view.enabled=!1),this.updateProjectionMatrix()}updateProjectionMatrix(){let e=(this.right-this.left)/(2*this.zoom),t=(this.top-this.bottom)/(2*this.zoom),i=(this.right+this.left)/2,r=(this.top+this.bottom)/2,s=i-e,o=i+e,a=r+t,c=r-t;if(this.view!==null&&this.view.enabled){let l=(this.right-this.left)/this.view.fullWidth/this.zoom,u=(this.top-this.bottom)/this.view.fullHeight/this.zoom;s+=l*this.view.offsetX,o=s+l*this.view.width,a-=u*this.view.offsetY,c=a-u*this.view.height}this.projectionMatrix.makeOrthographic(s,o,a,c,this.near,this.far,this.coordinateSystem,this.reversedDepth),this.projectionMatrixInverse.copy(this.projectionMatrix).invert()}toJSON(e){let t=super.toJSON(e);return t.object.zoom=this.zoom,t.object.left=this.left,t.object.right=this.right,t.object.top=this.top,t.object.bottom=this.bottom,t.object.near=this.near,t.object.far=this.far,this.view!==null&&(t.object.view=Object.assign({},this.view)),t}};var el=class extends Gt{constructor(e=[]){super(),this.isArrayCamera=!0,this.isMultiViewCamera=!1,this.cameras=e}};var Zh="\\[\\]\\.:\\/",Qx=new RegExp("["+Zh+"]","g"),Kh="[^"+Zh+"]",eb="[^"+Zh.replace("\\.","")+"]",tb=/((?:WC+[\/:])*)/.source.replace("WC",Kh),nb=/(WCOD+)?/.source.replace("WCOD",eb),ib=/(?:\.(WC+)(?:\[(.+)\])?)?/.source.replace("WC",Kh),rb=/\.(WC+)(?:\[(.+)\])?/.source.replace("WC",Kh),sb=new RegExp("^"+tb+nb+ib+rb+"$"),ob=["material","materials","bones","map"],Ch=class{constructor(e,t,i){let r=i||bt.parseTrackName(t);this._targetGroup=e,this._bindings=e.subscribe_(t,r)}getValue(e,t){this.bind();let i=this._targetGroup.nCachedObjects_,r=this._bindings[i];r!==void 0&&r.getValue(e,t)}setValue(e,t){let i=this._bindings;for(let r=this._targetGroup.nCachedObjects_,s=i.length;r!==s;++r)i[r].setValue(e,t)}bind(){let e=this._bindings;for(let t=this._targetGroup.nCachedObjects_,i=e.length;t!==i;++t)e[t].bind()}unbind(){let e=this._bindings;for(let t=this._targetGroup.nCachedObjects_,i=e.length;t!==i;++t)e[t].unbind()}},bt=class n{constructor(e,t,i){this.path=t,this.parsedPath=i||n.parseTrackName(t),this.node=n.findNode(e,this.parsedPath.nodeName),this.rootNode=e,this.getValue=this._getValue_unbound,this.setValue=this._setValue_unbound}static create(e,t,i){return e&&e.isAnimationObjectGroup?new n.Composite(e,t,i):new n(e,t,i)}static sanitizeNodeName(e){return e.replace(/\s/g,"_").replace(Qx,"")}static parseTrackName(e){let t=sb.exec(e);if(t===null)throw new Error("PropertyBinding: Cannot parse trackName: "+e);let i={nodeName:t[2],objectName:t[3],objectIndex:t[4],propertyName:t[5],propertyIndex:t[6]},r=i.nodeName&&i.nodeName.lastIndexOf(".");if(r!==void 0&&r!==-1){let s=i.nodeName.substring(r+1);ob.indexOf(s)!==-1&&(i.nodeName=i.nodeName.substring(0,r),i.objectName=s)}if(i.propertyName===null||i.propertyName.length===0)throw new Error("PropertyBinding: can not parse propertyName from trackName: "+e);return i}static findNode(e,t){if(t===void 0||t===""||t==="."||t===-1||t===e.name||t===e.uuid)return e;if(e.skeleton){let i=e.skeleton.getBoneByName(t);if(i!==void 0)return i}if(e.children){let i=function(s){for(let o=0;o<s.length;o++){let a=s[o];if(a.name===t||a.uuid===t)return a;let c=i(a.children);if(c)return c}return null},r=i(e.children);if(r)return r}return null}_getValue_unavailable(){}_setValue_unavailable(){}_getValue_direct(e,t){e[t]=this.targetObject[this.propertyName]}_getValue_array(e,t){let i=this.resolvedProperty;for(let r=0,s=i.length;r!==s;++r)e[t++]=i[r]}_getValue_arrayElement(e,t){e[t]=this.resolvedProperty[this.propertyIndex]}_getValue_toArray(e,t){this.resolvedProperty.toArray(e,t)}_setValue_direct(e,t){this.targetObject[this.propertyName]=e[t]}_setValue_direct_setNeedsUpdate(e,t){this.targetObject[this.propertyName]=e[t],this.targetObject.needsUpdate=!0}_setValue_direct_setMatrixWorldNeedsUpdate(e,t){this.targetObject[this.propertyName]=e[t],this.targetObject.matrixWorldNeedsUpdate=!0}_setValue_array(e,t){let i=this.resolvedProperty;for(let r=0,s=i.length;r!==s;++r)i[r]=e[t++]}_setValue_array_setNeedsUpdate(e,t){let i=this.resolvedProperty;for(let r=0,s=i.length;r!==s;++r)i[r]=e[t++];this.targetObject.needsUpdate=!0}_setValue_array_setMatrixWorldNeedsUpdate(e,t){let i=this.resolvedProperty;for(let r=0,s=i.length;r!==s;++r)i[r]=e[t++];this.targetObject.matrixWorldNeedsUpdate=!0}_setValue_arrayElement(e,t){this.resolvedProperty[this.propertyIndex]=e[t]}_setValue_arrayElement_setNeedsUpdate(e,t){this.resolvedProperty[this.propertyIndex]=e[t],this.targetObject.needsUpdate=!0}_setValue_arrayElement_setMatrixWorldNeedsUpdate(e,t){this.resolvedProperty[this.propertyIndex]=e[t],this.targetObject.matrixWorldNeedsUpdate=!0}_setValue_fromArray(e,t){this.resolvedProperty.fromArray(e,t)}_setValue_fromArray_setNeedsUpdate(e,t){this.resolvedProperty.fromArray(e,t),this.targetObject.needsUpdate=!0}_setValue_fromArray_setMatrixWorldNeedsUpdate(e,t){this.resolvedProperty.fromArray(e,t),this.targetObject.matrixWorldNeedsUpdate=!0}_getValue_unbound(e,t){this.bind(),this.getValue(e,t)}_setValue_unbound(e,t){this.bind(),this.setValue(e,t)}bind(){let e=this.node,t=this.parsedPath,i=t.objectName,r=t.propertyName,s=t.propertyIndex;if(e||(e=n.findNode(this.rootNode,t.nodeName),this.node=e),this.getValue=this._getValue_unavailable,this.setValue=this._setValue_unavailable,!e){console.warn("THREE.PropertyBinding: No target node found for track: "+this.path+".");return}if(i){let l=t.objectIndex;switch(i){case"materials":if(!e.material){console.error("THREE.PropertyBinding: Can not bind to material as node does not have a material.",this);return}if(!e.material.materials){console.error("THREE.PropertyBinding: Can not bind to material.materials as node.material does not have a materials array.",this);return}e=e.material.materials;break;case"bones":if(!e.skeleton){console.error("THREE.PropertyBinding: Can not bind to bones as node does not have a skeleton.",this);return}e=e.skeleton.bones;for(let u=0;u<e.length;u++)if(e[u].name===l){l=u;break}break;case"map":if("map"in e){e=e.map;break}if(!e.material){console.error("THREE.PropertyBinding: Can not bind to material as node does not have a material.",this);return}if(!e.material.map){console.error("THREE.PropertyBinding: Can not bind to material.map as node.material does not have a map.",this);return}e=e.material.map;break;default:if(e[i]===void 0){console.error("THREE.PropertyBinding: Can not bind to objectName of node undefined.",this);return}e=e[i]}if(l!==void 0){if(e[l]===void 0){console.error("THREE.PropertyBinding: Trying to bind to objectIndex of objectName, but is undefined.",this,e);return}e=e[l]}}let o=e[r];if(o===void 0){let l=t.nodeName;console.error("THREE.PropertyBinding: Trying to update property for track: "+l+"."+r+" but it wasn't found.",e);return}let a=this.Versioning.None;this.targetObject=e,e.isMaterial===!0?a=this.Versioning.NeedsUpdate:e.isObject3D===!0&&(a=this.Versioning.MatrixWorldNeedsUpdate);let c=this.BindingType.Direct;if(s!==void 0){if(r==="morphTargetInfluences"){if(!e.geometry){console.error("THREE.PropertyBinding: Can not bind to morphTargetInfluences because node does not have a geometry.",this);return}if(!e.geometry.morphAttributes){console.error("THREE.PropertyBinding: Can not bind to morphTargetInfluences because node does not have a geometry.morphAttributes.",this);return}e.morphTargetDictionary[s]!==void 0&&(s=e.morphTargetDictionary[s])}c=this.BindingType.ArrayElement,this.resolvedProperty=o,this.propertyIndex=s}else o.fromArray!==void 0&&o.toArray!==void 0?(c=this.BindingType.HasFromToArray,this.resolvedProperty=o):Array.isArray(o)?(c=this.BindingType.EntireArray,this.resolvedProperty=o):this.propertyName=r;this.getValue=this.GetterByBindingType[c],this.setValue=this.SetterByBindingTypeAndVersioning[c][a]}unbind(){this.node=null,this.getValue=this._getValue_unbound,this.setValue=this._setValue_unbound}};bt.Composite=Ch;bt.prototype.BindingType={Direct:0,EntireArray:1,ArrayElement:2,HasFromToArray:3};bt.prototype.Versioning={None:0,NeedsUpdate:1,MatrixWorldNeedsUpdate:2};bt.prototype.GetterByBindingType=[bt.prototype._getValue_direct,bt.prototype._getValue_array,bt.prototype._getValue_arrayElement,bt.prototype._getValue_toArray];bt.prototype.SetterByBindingTypeAndVersioning=[[bt.prototype._setValue_direct,bt.prototype._setValue_direct_setNeedsUpdate,bt.prototype._setValue_direct_setMatrixWorldNeedsUpdate],[bt.prototype._setValue_array,bt.prototype._setValue_array_setNeedsUpdate,bt.prototype._setValue_array_setMatrixWorldNeedsUpdate],[bt.prototype._setValue_arrayElement,bt.prototype._setValue_arrayElement_setNeedsUpdate,bt.prototype._setValue_arrayElement_setMatrixWorldNeedsUpdate],[bt.prototype._setValue_fromArray,bt.prototype._setValue_fromArray_setNeedsUpdate,bt.prototype._setValue_fromArray_setMatrixWorldNeedsUpdate]];var hD=new Float32Array(1);var bm=new dt,Ko=class{constructor(e,t,i=0,r=1/0){this.ray=new Li(e,t),this.near=i,this.far=r,this.camera=null,this.layers=new Ns,this.params={Mesh:{},Line:{threshold:1},LOD:{},Points:{threshold:1},Sprite:{}}}set(e,t){this.ray.set(e,t)}setFromCamera(e,t){t.isPerspectiveCamera?(this.ray.origin.setFromMatrixPosition(t.matrixWorld),this.ray.direction.set(e.x,e.y,.5).unproject(t).sub(this.ray.origin).normalize(),this.camera=t):t.isOrthographicCamera?(this.ray.origin.set(e.x,e.y,(t.near+t.far)/(t.near-t.far)).unproject(t),this.ray.direction.set(0,0,-1).transformDirection(t.matrixWorld),this.camera=t):console.error("THREE.Raycaster: Unsupported camera type: "+t.type)}setFromXRController(e){return bm.identity().extractRotation(e.matrixWorld),this.ray.origin.setFromMatrixPosition(e.matrixWorld),this.ray.direction.set(0,0,-1).applyMatrix4(bm),this}intersectObject(e,t=!0,i=[]){return Ph(e,this,i,t),i.sort(Sm),i}intersectObjects(e,t=!0,i=[]){for(let r=0,s=e.length;r<s;r++)Ph(e[r],this,i,t);return i.sort(Sm),i}};function Sm(n,e){return n.distance-e.distance}function Ph(n,e,t,i){let r=!0;if(n.layers.test(e.layers)&&n.raycast(e,t)===!1&&(r=!1),r===!0&&i===!0){let s=n.children;for(let o=0,a=s.length;o<a;o++)Ph(s[o],e,t,!0)}}var Fs=class{constructor(e=1,t=0,i=0){this.radius=e,this.phi=t,this.theta=i}set(e,t,i){return this.radius=e,this.phi=t,this.theta=i,this}copy(e){return this.radius=e.radius,this.phi=e.phi,this.theta=e.theta,this}makeSafe(){return this.phi=je(this.phi,1e-6,Math.PI-1e-6),this}setFromVector3(e){return this.setFromCartesianCoords(e.x,e.y,e.z)}setFromCartesianCoords(e,t,i){return this.radius=Math.sqrt(e*e+t*t+i*i),this.radius===0?(this.theta=0,this.phi=0):(this.theta=Math.atan2(e,i),this.phi=Math.acos(je(t/this.radius,-1,1))),this}clone(){return new this.constructor().copy(this)}};var Jo=class extends li{constructor(e,t=null){super(),this.object=e,this.domElement=t,this.enabled=!0,this.state=-1,this.keys={},this.mouseButtons={LEFT:null,MIDDLE:null,RIGHT:null},this.touches={ONE:null,TWO:null}}connect(e){if(e===void 0){console.warn("THREE.Controls: connect() now requires an element.");return}this.domElement!==null&&this.disconnect(),this.domElement=e}disconnect(){}dispose(){}update(){}};function Jh(n,e,t,i){let r=ab(i);switch(t){case $h:return n*e;case pl:return n*e/r.components*r.byteLength;case ml:return n*e/r.components*r.byteLength;case Gh:return n*e*2/r.components*r.byteLength;case gl:return n*e*2/r.components*r.byteLength;case Hh:return n*e*3/r.components*r.byteLength;case Vn:return n*e*4/r.components*r.byteLength;case _l:return n*e*4/r.components*r.byteLength;case ta:case na:return Math.floor((n+3)/4)*Math.floor((e+3)/4)*8;case ia:case ra:return Math.floor((n+3)/4)*Math.floor((e+3)/4)*16;case vl:case bl:return Math.max(n,16)*Math.max(e,8)/4;case yl:case xl:return Math.max(n,8)*Math.max(e,8)/2;case Sl:case Ml:return Math.floor((n+3)/4)*Math.floor((e+3)/4)*8;case El:return Math.floor((n+3)/4)*Math.floor((e+3)/4)*16;case wl:return Math.floor((n+3)/4)*Math.floor((e+3)/4)*16;case Tl:return Math.floor((n+4)/5)*Math.floor((e+3)/4)*16;case Al:return Math.floor((n+4)/5)*Math.floor((e+4)/5)*16;case Rl:return Math.floor((n+5)/6)*Math.floor((e+4)/5)*16;case Cl:return Math.floor((n+5)/6)*Math.floor((e+5)/6)*16;case Pl:return Math.floor((n+7)/8)*Math.floor((e+4)/5)*16;case Il:return Math.floor((n+7)/8)*Math.floor((e+5)/6)*16;case Dl:return Math.floor((n+7)/8)*Math.floor((e+7)/8)*16;case Nl:return Math.floor((n+9)/10)*Math.floor((e+4)/5)*16;case Ll:return Math.floor((n+9)/10)*Math.floor((e+5)/6)*16;case Ul:return Math.floor((n+9)/10)*Math.floor((e+7)/8)*16;case Ol:return Math.floor((n+9)/10)*Math.floor((e+9)/10)*16;case Fl:return Math.floor((n+11)/12)*Math.floor((e+9)/10)*16;case kl:return Math.floor((n+11)/12)*Math.floor((e+11)/12)*16;case Bl:case zl:case Vl:return Math.ceil(n/4)*Math.ceil(e/4)*16;case $l:case Hl:return Math.ceil(n/4)*Math.ceil(e/4)*8;case Gl:case Wl:return Math.ceil(n/4)*Math.ceil(e/4)*16}throw new Error(`Unable to determine texture byte length for ${t} format.`)}function ab(n){switch(n){case gi:case kh:return{byteLength:1,components:1};case ks:case Bh:case Bs:return{byteLength:2,components:1};case dl:case fl:return{byteLength:2,components:4};case lr:case hl:case ti:return{byteLength:4,components:1};case zh:case Vh:return{byteLength:4,components:3}}throw new Error(`Unknown texture type ${n}.`)}typeof __THREE_DEVTOOLS__<"u"&&__THREE_DEVTOOLS__.dispatchEvent(new CustomEvent("register",{detail:{revision:"180"}}));typeof window<"u"&&(window.__THREE__?console.warn("WARNING: Multiple instances of Three.js being imported."):window.__THREE__="180");function zg(){let n=null,e=!1,t=null,i=null;function r(s,o){t(s,o),i=n.requestAnimationFrame(r)}return{start:function(){e!==!0&&t!==null&&(i=n.requestAnimationFrame(r),e=!0)},stop:function(){n.cancelAnimationFrame(i),e=!1},setAnimationLoop:function(s){t=s},setContext:function(s){n=s}}}function lb(n){let e=new WeakMap;function t(a,c){let l=a.array,u=a.usage,d=l.byteLength,f=n.createBuffer();n.bindBuffer(c,f),n.bufferData(c,l,u),a.onUploadCallback();let p;if(l instanceof Float32Array)p=n.FLOAT;else if(typeof Float16Array<"u"&&l instanceof Float16Array)p=n.HALF_FLOAT;else if(l instanceof Uint16Array)a.isFloat16BufferAttribute?p=n.HALF_FLOAT:p=n.UNSIGNED_SHORT;else if(l instanceof Int16Array)p=n.SHORT;else if(l instanceof Uint32Array)p=n.UNSIGNED_INT;else if(l instanceof Int32Array)p=n.INT;else if(l instanceof Int8Array)p=n.BYTE;else if(l instanceof Uint8Array)p=n.UNSIGNED_BYTE;else if(l instanceof Uint8ClampedArray)p=n.UNSIGNED_BYTE;else throw new Error("THREE.WebGLAttributes: Unsupported buffer data format: "+l);return{buffer:f,type:p,bytesPerElement:l.BYTES_PER_ELEMENT,version:a.version,size:d}}function i(a,c,l){let u=c.array,d=c.updateRanges;if(n.bindBuffer(l,a),d.length===0)n.bufferSubData(l,0,u);else{d.sort((p,_)=>p.start-_.start);let f=0;for(let p=1;p<d.length;p++){let _=d[f],g=d[p];g.start<=_.start+_.count+1?_.count=Math.max(_.count,g.start+g.count-_.start):(++f,d[f]=g)}d.length=f+1;for(let p=0,_=d.length;p<_;p++){let g=d[p];n.bufferSubData(l,g.start*u.BYTES_PER_ELEMENT,u,g.start,g.count)}c.clearUpdateRanges()}c.onUploadCallback()}function r(a){return a.isInterleavedBufferAttribute&&(a=a.data),e.get(a)}function s(a){a.isInterleavedBufferAttribute&&(a=a.data);let c=e.get(a);c&&(n.deleteBuffer(c.buffer),e.delete(a))}function o(a,c){if(a.isInterleavedBufferAttribute&&(a=a.data),a.isGLBufferAttribute){let u=e.get(a);(!u||u.version<a.version)&&e.set(a,{buffer:a.buffer,type:a.type,bytesPerElement:a.elementSize,version:a.version});return}let l=e.get(a);if(l===void 0)e.set(a,t(a,c));else if(l.version<a.version){if(l.size!==a.array.byteLength)throw new Error("THREE.WebGLAttributes: The size of the buffer attribute's array buffer does not match the original size. Resizing buffer attributes is not supported.");i(l.buffer,a,c),l.version=a.version}}return{get:r,remove:s,update:o}}var ub=`#ifdef USE_ALPHAHASH
	if ( diffuseColor.a < getAlphaHashThreshold( vPosition ) ) discard;
#endif`,hb=`#ifdef USE_ALPHAHASH
	const float ALPHA_HASH_SCALE = 0.05;
	float hash2D( vec2 value ) {
		return fract( 1.0e4 * sin( 17.0 * value.x + 0.1 * value.y ) * ( 0.1 + abs( sin( 13.0 * value.y + value.x ) ) ) );
	}
	float hash3D( vec3 value ) {
		return hash2D( vec2( hash2D( value.xy ), value.z ) );
	}
	float getAlphaHashThreshold( vec3 position ) {
		float maxDeriv = max(
			length( dFdx( position.xyz ) ),
			length( dFdy( position.xyz ) )
		);
		float pixScale = 1.0 / ( ALPHA_HASH_SCALE * maxDeriv );
		vec2 pixScales = vec2(
			exp2( floor( log2( pixScale ) ) ),
			exp2( ceil( log2( pixScale ) ) )
		);
		vec2 alpha = vec2(
			hash3D( floor( pixScales.x * position.xyz ) ),
			hash3D( floor( pixScales.y * position.xyz ) )
		);
		float lerpFactor = fract( log2( pixScale ) );
		float x = ( 1.0 - lerpFactor ) * alpha.x + lerpFactor * alpha.y;
		float a = min( lerpFactor, 1.0 - lerpFactor );
		vec3 cases = vec3(
			x * x / ( 2.0 * a * ( 1.0 - a ) ),
			( x - 0.5 * a ) / ( 1.0 - a ),
			1.0 - ( ( 1.0 - x ) * ( 1.0 - x ) / ( 2.0 * a * ( 1.0 - a ) ) )
		);
		float threshold = ( x < ( 1.0 - a ) )
			? ( ( x < a ) ? cases.x : cases.y )
			: cases.z;
		return clamp( threshold , 1.0e-6, 1.0 );
	}
#endif`,db=`#ifdef USE_ALPHAMAP
	diffuseColor.a *= texture2D( alphaMap, vAlphaMapUv ).g;
#endif`,fb=`#ifdef USE_ALPHAMAP
	uniform sampler2D alphaMap;
#endif`,pb=`#ifdef USE_ALPHATEST
	#ifdef ALPHA_TO_COVERAGE
	diffuseColor.a = smoothstep( alphaTest, alphaTest + fwidth( diffuseColor.a ), diffuseColor.a );
	if ( diffuseColor.a == 0.0 ) discard;
	#else
	if ( diffuseColor.a < alphaTest ) discard;
	#endif
#endif`,mb=`#ifdef USE_ALPHATEST
	uniform float alphaTest;
#endif`,gb=`#ifdef USE_AOMAP
	float ambientOcclusion = ( texture2D( aoMap, vAoMapUv ).r - 1.0 ) * aoMapIntensity + 1.0;
	reflectedLight.indirectDiffuse *= ambientOcclusion;
	#if defined( USE_CLEARCOAT ) 
		clearcoatSpecularIndirect *= ambientOcclusion;
	#endif
	#if defined( USE_SHEEN ) 
		sheenSpecularIndirect *= ambientOcclusion;
	#endif
	#if defined( USE_ENVMAP ) && defined( STANDARD )
		float dotNV = saturate( dot( geometryNormal, geometryViewDir ) );
		reflectedLight.indirectSpecular *= computeSpecularOcclusion( dotNV, ambientOcclusion, material.roughness );
	#endif
#endif`,_b=`#ifdef USE_AOMAP
	uniform sampler2D aoMap;
	uniform float aoMapIntensity;
#endif`,yb=`#ifdef USE_BATCHING
	#if ! defined( GL_ANGLE_multi_draw )
	#define gl_DrawID _gl_DrawID
	uniform int _gl_DrawID;
	#endif
	uniform highp sampler2D batchingTexture;
	uniform highp usampler2D batchingIdTexture;
	mat4 getBatchingMatrix( const in float i ) {
		int size = textureSize( batchingTexture, 0 ).x;
		int j = int( i ) * 4;
		int x = j % size;
		int y = j / size;
		vec4 v1 = texelFetch( batchingTexture, ivec2( x, y ), 0 );
		vec4 v2 = texelFetch( batchingTexture, ivec2( x + 1, y ), 0 );
		vec4 v3 = texelFetch( batchingTexture, ivec2( x + 2, y ), 0 );
		vec4 v4 = texelFetch( batchingTexture, ivec2( x + 3, y ), 0 );
		return mat4( v1, v2, v3, v4 );
	}
	float getIndirectIndex( const in int i ) {
		int size = textureSize( batchingIdTexture, 0 ).x;
		int x = i % size;
		int y = i / size;
		return float( texelFetch( batchingIdTexture, ivec2( x, y ), 0 ).r );
	}
#endif
#ifdef USE_BATCHING_COLOR
	uniform sampler2D batchingColorTexture;
	vec3 getBatchingColor( const in float i ) {
		int size = textureSize( batchingColorTexture, 0 ).x;
		int j = int( i );
		int x = j % size;
		int y = j / size;
		return texelFetch( batchingColorTexture, ivec2( x, y ), 0 ).rgb;
	}
#endif`,vb=`#ifdef USE_BATCHING
	mat4 batchingMatrix = getBatchingMatrix( getIndirectIndex( gl_DrawID ) );
#endif`,xb=`vec3 transformed = vec3( position );
#ifdef USE_ALPHAHASH
	vPosition = vec3( position );
#endif`,bb=`vec3 objectNormal = vec3( normal );
#ifdef USE_TANGENT
	vec3 objectTangent = vec3( tangent.xyz );
#endif`,Sb=`float G_BlinnPhong_Implicit( ) {
	return 0.25;
}
float D_BlinnPhong( const in float shininess, const in float dotNH ) {
	return RECIPROCAL_PI * ( shininess * 0.5 + 1.0 ) * pow( dotNH, shininess );
}
vec3 BRDF_BlinnPhong( const in vec3 lightDir, const in vec3 viewDir, const in vec3 normal, const in vec3 specularColor, const in float shininess ) {
	vec3 halfDir = normalize( lightDir + viewDir );
	float dotNH = saturate( dot( normal, halfDir ) );
	float dotVH = saturate( dot( viewDir, halfDir ) );
	vec3 F = F_Schlick( specularColor, 1.0, dotVH );
	float G = G_BlinnPhong_Implicit( );
	float D = D_BlinnPhong( shininess, dotNH );
	return F * ( G * D );
} // validated`,Mb=`#ifdef USE_IRIDESCENCE
	const mat3 XYZ_TO_REC709 = mat3(
		 3.2404542, -0.9692660,  0.0556434,
		-1.5371385,  1.8760108, -0.2040259,
		-0.4985314,  0.0415560,  1.0572252
	);
	vec3 Fresnel0ToIor( vec3 fresnel0 ) {
		vec3 sqrtF0 = sqrt( fresnel0 );
		return ( vec3( 1.0 ) + sqrtF0 ) / ( vec3( 1.0 ) - sqrtF0 );
	}
	vec3 IorToFresnel0( vec3 transmittedIor, float incidentIor ) {
		return pow2( ( transmittedIor - vec3( incidentIor ) ) / ( transmittedIor + vec3( incidentIor ) ) );
	}
	float IorToFresnel0( float transmittedIor, float incidentIor ) {
		return pow2( ( transmittedIor - incidentIor ) / ( transmittedIor + incidentIor ));
	}
	vec3 evalSensitivity( float OPD, vec3 shift ) {
		float phase = 2.0 * PI * OPD * 1.0e-9;
		vec3 val = vec3( 5.4856e-13, 4.4201e-13, 5.2481e-13 );
		vec3 pos = vec3( 1.6810e+06, 1.7953e+06, 2.2084e+06 );
		vec3 var = vec3( 4.3278e+09, 9.3046e+09, 6.6121e+09 );
		vec3 xyz = val * sqrt( 2.0 * PI * var ) * cos( pos * phase + shift ) * exp( - pow2( phase ) * var );
		xyz.x += 9.7470e-14 * sqrt( 2.0 * PI * 4.5282e+09 ) * cos( 2.2399e+06 * phase + shift[ 0 ] ) * exp( - 4.5282e+09 * pow2( phase ) );
		xyz /= 1.0685e-7;
		vec3 rgb = XYZ_TO_REC709 * xyz;
		return rgb;
	}
	vec3 evalIridescence( float outsideIOR, float eta2, float cosTheta1, float thinFilmThickness, vec3 baseF0 ) {
		vec3 I;
		float iridescenceIOR = mix( outsideIOR, eta2, smoothstep( 0.0, 0.03, thinFilmThickness ) );
		float sinTheta2Sq = pow2( outsideIOR / iridescenceIOR ) * ( 1.0 - pow2( cosTheta1 ) );
		float cosTheta2Sq = 1.0 - sinTheta2Sq;
		if ( cosTheta2Sq < 0.0 ) {
			return vec3( 1.0 );
		}
		float cosTheta2 = sqrt( cosTheta2Sq );
		float R0 = IorToFresnel0( iridescenceIOR, outsideIOR );
		float R12 = F_Schlick( R0, 1.0, cosTheta1 );
		float T121 = 1.0 - R12;
		float phi12 = 0.0;
		if ( iridescenceIOR < outsideIOR ) phi12 = PI;
		float phi21 = PI - phi12;
		vec3 baseIOR = Fresnel0ToIor( clamp( baseF0, 0.0, 0.9999 ) );		vec3 R1 = IorToFresnel0( baseIOR, iridescenceIOR );
		vec3 R23 = F_Schlick( R1, 1.0, cosTheta2 );
		vec3 phi23 = vec3( 0.0 );
		if ( baseIOR[ 0 ] < iridescenceIOR ) phi23[ 0 ] = PI;
		if ( baseIOR[ 1 ] < iridescenceIOR ) phi23[ 1 ] = PI;
		if ( baseIOR[ 2 ] < iridescenceIOR ) phi23[ 2 ] = PI;
		float OPD = 2.0 * iridescenceIOR * thinFilmThickness * cosTheta2;
		vec3 phi = vec3( phi21 ) + phi23;
		vec3 R123 = clamp( R12 * R23, 1e-5, 0.9999 );
		vec3 r123 = sqrt( R123 );
		vec3 Rs = pow2( T121 ) * R23 / ( vec3( 1.0 ) - R123 );
		vec3 C0 = R12 + Rs;
		I = C0;
		vec3 Cm = Rs - T121;
		for ( int m = 1; m <= 2; ++ m ) {
			Cm *= r123;
			vec3 Sm = 2.0 * evalSensitivity( float( m ) * OPD, float( m ) * phi );
			I += Cm * Sm;
		}
		return max( I, vec3( 0.0 ) );
	}
#endif`,Eb=`#ifdef USE_BUMPMAP
	uniform sampler2D bumpMap;
	uniform float bumpScale;
	vec2 dHdxy_fwd() {
		vec2 dSTdx = dFdx( vBumpMapUv );
		vec2 dSTdy = dFdy( vBumpMapUv );
		float Hll = bumpScale * texture2D( bumpMap, vBumpMapUv ).x;
		float dBx = bumpScale * texture2D( bumpMap, vBumpMapUv + dSTdx ).x - Hll;
		float dBy = bumpScale * texture2D( bumpMap, vBumpMapUv + dSTdy ).x - Hll;
		return vec2( dBx, dBy );
	}
	vec3 perturbNormalArb( vec3 surf_pos, vec3 surf_norm, vec2 dHdxy, float faceDirection ) {
		vec3 vSigmaX = normalize( dFdx( surf_pos.xyz ) );
		vec3 vSigmaY = normalize( dFdy( surf_pos.xyz ) );
		vec3 vN = surf_norm;
		vec3 R1 = cross( vSigmaY, vN );
		vec3 R2 = cross( vN, vSigmaX );
		float fDet = dot( vSigmaX, R1 ) * faceDirection;
		vec3 vGrad = sign( fDet ) * ( dHdxy.x * R1 + dHdxy.y * R2 );
		return normalize( abs( fDet ) * surf_norm - vGrad );
	}
#endif`,wb=`#if NUM_CLIPPING_PLANES > 0
	vec4 plane;
	#ifdef ALPHA_TO_COVERAGE
		float distanceToPlane, distanceGradient;
		float clipOpacity = 1.0;
		#pragma unroll_loop_start
		for ( int i = 0; i < UNION_CLIPPING_PLANES; i ++ ) {
			plane = clippingPlanes[ i ];
			distanceToPlane = - dot( vClipPosition, plane.xyz ) + plane.w;
			distanceGradient = fwidth( distanceToPlane ) / 2.0;
			clipOpacity *= smoothstep( - distanceGradient, distanceGradient, distanceToPlane );
			if ( clipOpacity == 0.0 ) discard;
		}
		#pragma unroll_loop_end
		#if UNION_CLIPPING_PLANES < NUM_CLIPPING_PLANES
			float unionClipOpacity = 1.0;
			#pragma unroll_loop_start
			for ( int i = UNION_CLIPPING_PLANES; i < NUM_CLIPPING_PLANES; i ++ ) {
				plane = clippingPlanes[ i ];
				distanceToPlane = - dot( vClipPosition, plane.xyz ) + plane.w;
				distanceGradient = fwidth( distanceToPlane ) / 2.0;
				unionClipOpacity *= 1.0 - smoothstep( - distanceGradient, distanceGradient, distanceToPlane );
			}
			#pragma unroll_loop_end
			clipOpacity *= 1.0 - unionClipOpacity;
		#endif
		diffuseColor.a *= clipOpacity;
		if ( diffuseColor.a == 0.0 ) discard;
	#else
		#pragma unroll_loop_start
		for ( int i = 0; i < UNION_CLIPPING_PLANES; i ++ ) {
			plane = clippingPlanes[ i ];
			if ( dot( vClipPosition, plane.xyz ) > plane.w ) discard;
		}
		#pragma unroll_loop_end
		#if UNION_CLIPPING_PLANES < NUM_CLIPPING_PLANES
			bool clipped = true;
			#pragma unroll_loop_start
			for ( int i = UNION_CLIPPING_PLANES; i < NUM_CLIPPING_PLANES; i ++ ) {
				plane = clippingPlanes[ i ];
				clipped = ( dot( vClipPosition, plane.xyz ) > plane.w ) && clipped;
			}
			#pragma unroll_loop_end
			if ( clipped ) discard;
		#endif
	#endif
#endif`,Tb=`#if NUM_CLIPPING_PLANES > 0
	varying vec3 vClipPosition;
	uniform vec4 clippingPlanes[ NUM_CLIPPING_PLANES ];
#endif`,Ab=`#if NUM_CLIPPING_PLANES > 0
	varying vec3 vClipPosition;
#endif`,Rb=`#if NUM_CLIPPING_PLANES > 0
	vClipPosition = - mvPosition.xyz;
#endif`,Cb=`#if defined( USE_COLOR_ALPHA )
	diffuseColor *= vColor;
#elif defined( USE_COLOR )
	diffuseColor.rgb *= vColor;
#endif`,Pb=`#if defined( USE_COLOR_ALPHA )
	varying vec4 vColor;
#elif defined( USE_COLOR )
	varying vec3 vColor;
#endif`,Ib=`#if defined( USE_COLOR_ALPHA )
	varying vec4 vColor;
#elif defined( USE_COLOR ) || defined( USE_INSTANCING_COLOR ) || defined( USE_BATCHING_COLOR )
	varying vec3 vColor;
#endif`,Db=`#if defined( USE_COLOR_ALPHA )
	vColor = vec4( 1.0 );
#elif defined( USE_COLOR ) || defined( USE_INSTANCING_COLOR ) || defined( USE_BATCHING_COLOR )
	vColor = vec3( 1.0 );
#endif
#ifdef USE_COLOR
	vColor *= color;
#endif
#ifdef USE_INSTANCING_COLOR
	vColor.xyz *= instanceColor.xyz;
#endif
#ifdef USE_BATCHING_COLOR
	vec3 batchingColor = getBatchingColor( getIndirectIndex( gl_DrawID ) );
	vColor.xyz *= batchingColor.xyz;
#endif`,Nb=`#define PI 3.141592653589793
#define PI2 6.283185307179586
#define PI_HALF 1.5707963267948966
#define RECIPROCAL_PI 0.3183098861837907
#define RECIPROCAL_PI2 0.15915494309189535
#define EPSILON 1e-6
#ifndef saturate
#define saturate( a ) clamp( a, 0.0, 1.0 )
#endif
#define whiteComplement( a ) ( 1.0 - saturate( a ) )
float pow2( const in float x ) { return x*x; }
vec3 pow2( const in vec3 x ) { return x*x; }
float pow3( const in float x ) { return x*x*x; }
float pow4( const in float x ) { float x2 = x*x; return x2*x2; }
float max3( const in vec3 v ) { return max( max( v.x, v.y ), v.z ); }
float average( const in vec3 v ) { return dot( v, vec3( 0.3333333 ) ); }
highp float rand( const in vec2 uv ) {
	const highp float a = 12.9898, b = 78.233, c = 43758.5453;
	highp float dt = dot( uv.xy, vec2( a,b ) ), sn = mod( dt, PI );
	return fract( sin( sn ) * c );
}
#ifdef HIGH_PRECISION
	float precisionSafeLength( vec3 v ) { return length( v ); }
#else
	float precisionSafeLength( vec3 v ) {
		float maxComponent = max3( abs( v ) );
		return length( v / maxComponent ) * maxComponent;
	}
#endif
struct IncidentLight {
	vec3 color;
	vec3 direction;
	bool visible;
};
struct ReflectedLight {
	vec3 directDiffuse;
	vec3 directSpecular;
	vec3 indirectDiffuse;
	vec3 indirectSpecular;
};
#ifdef USE_ALPHAHASH
	varying vec3 vPosition;
#endif
vec3 transformDirection( in vec3 dir, in mat4 matrix ) {
	return normalize( ( matrix * vec4( dir, 0.0 ) ).xyz );
}
vec3 inverseTransformDirection( in vec3 dir, in mat4 matrix ) {
	return normalize( ( vec4( dir, 0.0 ) * matrix ).xyz );
}
mat3 transposeMat3( const in mat3 m ) {
	mat3 tmp;
	tmp[ 0 ] = vec3( m[ 0 ].x, m[ 1 ].x, m[ 2 ].x );
	tmp[ 1 ] = vec3( m[ 0 ].y, m[ 1 ].y, m[ 2 ].y );
	tmp[ 2 ] = vec3( m[ 0 ].z, m[ 1 ].z, m[ 2 ].z );
	return tmp;
}
bool isPerspectiveMatrix( mat4 m ) {
	return m[ 2 ][ 3 ] == - 1.0;
}
vec2 equirectUv( in vec3 dir ) {
	float u = atan( dir.z, dir.x ) * RECIPROCAL_PI2 + 0.5;
	float v = asin( clamp( dir.y, - 1.0, 1.0 ) ) * RECIPROCAL_PI + 0.5;
	return vec2( u, v );
}
vec3 BRDF_Lambert( const in vec3 diffuseColor ) {
	return RECIPROCAL_PI * diffuseColor;
}
vec3 F_Schlick( const in vec3 f0, const in float f90, const in float dotVH ) {
	float fresnel = exp2( ( - 5.55473 * dotVH - 6.98316 ) * dotVH );
	return f0 * ( 1.0 - fresnel ) + ( f90 * fresnel );
}
float F_Schlick( const in float f0, const in float f90, const in float dotVH ) {
	float fresnel = exp2( ( - 5.55473 * dotVH - 6.98316 ) * dotVH );
	return f0 * ( 1.0 - fresnel ) + ( f90 * fresnel );
} // validated`,Lb=`#ifdef ENVMAP_TYPE_CUBE_UV
	#define cubeUV_minMipLevel 4.0
	#define cubeUV_minTileSize 16.0
	float getFace( vec3 direction ) {
		vec3 absDirection = abs( direction );
		float face = - 1.0;
		if ( absDirection.x > absDirection.z ) {
			if ( absDirection.x > absDirection.y )
				face = direction.x > 0.0 ? 0.0 : 3.0;
			else
				face = direction.y > 0.0 ? 1.0 : 4.0;
		} else {
			if ( absDirection.z > absDirection.y )
				face = direction.z > 0.0 ? 2.0 : 5.0;
			else
				face = direction.y > 0.0 ? 1.0 : 4.0;
		}
		return face;
	}
	vec2 getUV( vec3 direction, float face ) {
		vec2 uv;
		if ( face == 0.0 ) {
			uv = vec2( direction.z, direction.y ) / abs( direction.x );
		} else if ( face == 1.0 ) {
			uv = vec2( - direction.x, - direction.z ) / abs( direction.y );
		} else if ( face == 2.0 ) {
			uv = vec2( - direction.x, direction.y ) / abs( direction.z );
		} else if ( face == 3.0 ) {
			uv = vec2( - direction.z, direction.y ) / abs( direction.x );
		} else if ( face == 4.0 ) {
			uv = vec2( - direction.x, direction.z ) / abs( direction.y );
		} else {
			uv = vec2( direction.x, direction.y ) / abs( direction.z );
		}
		return 0.5 * ( uv + 1.0 );
	}
	vec3 bilinearCubeUV( sampler2D envMap, vec3 direction, float mipInt ) {
		float face = getFace( direction );
		float filterInt = max( cubeUV_minMipLevel - mipInt, 0.0 );
		mipInt = max( mipInt, cubeUV_minMipLevel );
		float faceSize = exp2( mipInt );
		highp vec2 uv = getUV( direction, face ) * ( faceSize - 2.0 ) + 1.0;
		if ( face > 2.0 ) {
			uv.y += faceSize;
			face -= 3.0;
		}
		uv.x += face * faceSize;
		uv.x += filterInt * 3.0 * cubeUV_minTileSize;
		uv.y += 4.0 * ( exp2( CUBEUV_MAX_MIP ) - faceSize );
		uv.x *= CUBEUV_TEXEL_WIDTH;
		uv.y *= CUBEUV_TEXEL_HEIGHT;
		#ifdef texture2DGradEXT
			return texture2DGradEXT( envMap, uv, vec2( 0.0 ), vec2( 0.0 ) ).rgb;
		#else
			return texture2D( envMap, uv ).rgb;
		#endif
	}
	#define cubeUV_r0 1.0
	#define cubeUV_m0 - 2.0
	#define cubeUV_r1 0.8
	#define cubeUV_m1 - 1.0
	#define cubeUV_r4 0.4
	#define cubeUV_m4 2.0
	#define cubeUV_r5 0.305
	#define cubeUV_m5 3.0
	#define cubeUV_r6 0.21
	#define cubeUV_m6 4.0
	float roughnessToMip( float roughness ) {
		float mip = 0.0;
		if ( roughness >= cubeUV_r1 ) {
			mip = ( cubeUV_r0 - roughness ) * ( cubeUV_m1 - cubeUV_m0 ) / ( cubeUV_r0 - cubeUV_r1 ) + cubeUV_m0;
		} else if ( roughness >= cubeUV_r4 ) {
			mip = ( cubeUV_r1 - roughness ) * ( cubeUV_m4 - cubeUV_m1 ) / ( cubeUV_r1 - cubeUV_r4 ) + cubeUV_m1;
		} else if ( roughness >= cubeUV_r5 ) {
			mip = ( cubeUV_r4 - roughness ) * ( cubeUV_m5 - cubeUV_m4 ) / ( cubeUV_r4 - cubeUV_r5 ) + cubeUV_m4;
		} else if ( roughness >= cubeUV_r6 ) {
			mip = ( cubeUV_r5 - roughness ) * ( cubeUV_m6 - cubeUV_m5 ) / ( cubeUV_r5 - cubeUV_r6 ) + cubeUV_m5;
		} else {
			mip = - 2.0 * log2( 1.16 * roughness );		}
		return mip;
	}
	vec4 textureCubeUV( sampler2D envMap, vec3 sampleDir, float roughness ) {
		float mip = clamp( roughnessToMip( roughness ), cubeUV_m0, CUBEUV_MAX_MIP );
		float mipF = fract( mip );
		float mipInt = floor( mip );
		vec3 color0 = bilinearCubeUV( envMap, sampleDir, mipInt );
		if ( mipF == 0.0 ) {
			return vec4( color0, 1.0 );
		} else {
			vec3 color1 = bilinearCubeUV( envMap, sampleDir, mipInt + 1.0 );
			return vec4( mix( color0, color1, mipF ), 1.0 );
		}
	}
#endif`,Ub=`vec3 transformedNormal = objectNormal;
#ifdef USE_TANGENT
	vec3 transformedTangent = objectTangent;
#endif
#ifdef USE_BATCHING
	mat3 bm = mat3( batchingMatrix );
	transformedNormal /= vec3( dot( bm[ 0 ], bm[ 0 ] ), dot( bm[ 1 ], bm[ 1 ] ), dot( bm[ 2 ], bm[ 2 ] ) );
	transformedNormal = bm * transformedNormal;
	#ifdef USE_TANGENT
		transformedTangent = bm * transformedTangent;
	#endif
#endif
#ifdef USE_INSTANCING
	mat3 im = mat3( instanceMatrix );
	transformedNormal /= vec3( dot( im[ 0 ], im[ 0 ] ), dot( im[ 1 ], im[ 1 ] ), dot( im[ 2 ], im[ 2 ] ) );
	transformedNormal = im * transformedNormal;
	#ifdef USE_TANGENT
		transformedTangent = im * transformedTangent;
	#endif
#endif
transformedNormal = normalMatrix * transformedNormal;
#ifdef FLIP_SIDED
	transformedNormal = - transformedNormal;
#endif
#ifdef USE_TANGENT
	transformedTangent = ( modelViewMatrix * vec4( transformedTangent, 0.0 ) ).xyz;
	#ifdef FLIP_SIDED
		transformedTangent = - transformedTangent;
	#endif
#endif`,Ob=`#ifdef USE_DISPLACEMENTMAP
	uniform sampler2D displacementMap;
	uniform float displacementScale;
	uniform float displacementBias;
#endif`,Fb=`#ifdef USE_DISPLACEMENTMAP
	transformed += normalize( objectNormal ) * ( texture2D( displacementMap, vDisplacementMapUv ).x * displacementScale + displacementBias );
#endif`,kb=`#ifdef USE_EMISSIVEMAP
	vec4 emissiveColor = texture2D( emissiveMap, vEmissiveMapUv );
	#ifdef DECODE_VIDEO_TEXTURE_EMISSIVE
		emissiveColor = sRGBTransferEOTF( emissiveColor );
	#endif
	totalEmissiveRadiance *= emissiveColor.rgb;
#endif`,Bb=`#ifdef USE_EMISSIVEMAP
	uniform sampler2D emissiveMap;
#endif`,zb="gl_FragColor = linearToOutputTexel( gl_FragColor );",Vb=`vec4 LinearTransferOETF( in vec4 value ) {
	return value;
}
vec4 sRGBTransferEOTF( in vec4 value ) {
	return vec4( mix( pow( value.rgb * 0.9478672986 + vec3( 0.0521327014 ), vec3( 2.4 ) ), value.rgb * 0.0773993808, vec3( lessThanEqual( value.rgb, vec3( 0.04045 ) ) ) ), value.a );
}
vec4 sRGBTransferOETF( in vec4 value ) {
	return vec4( mix( pow( value.rgb, vec3( 0.41666 ) ) * 1.055 - vec3( 0.055 ), value.rgb * 12.92, vec3( lessThanEqual( value.rgb, vec3( 0.0031308 ) ) ) ), value.a );
}`,$b=`#ifdef USE_ENVMAP
	#ifdef ENV_WORLDPOS
		vec3 cameraToFrag;
		if ( isOrthographic ) {
			cameraToFrag = normalize( vec3( - viewMatrix[ 0 ][ 2 ], - viewMatrix[ 1 ][ 2 ], - viewMatrix[ 2 ][ 2 ] ) );
		} else {
			cameraToFrag = normalize( vWorldPosition - cameraPosition );
		}
		vec3 worldNormal = inverseTransformDirection( normal, viewMatrix );
		#ifdef ENVMAP_MODE_REFLECTION
			vec3 reflectVec = reflect( cameraToFrag, worldNormal );
		#else
			vec3 reflectVec = refract( cameraToFrag, worldNormal, refractionRatio );
		#endif
	#else
		vec3 reflectVec = vReflect;
	#endif
	#ifdef ENVMAP_TYPE_CUBE
		vec4 envColor = textureCube( envMap, envMapRotation * vec3( flipEnvMap * reflectVec.x, reflectVec.yz ) );
	#else
		vec4 envColor = vec4( 0.0 );
	#endif
	#ifdef ENVMAP_BLENDING_MULTIPLY
		outgoingLight = mix( outgoingLight, outgoingLight * envColor.xyz, specularStrength * reflectivity );
	#elif defined( ENVMAP_BLENDING_MIX )
		outgoingLight = mix( outgoingLight, envColor.xyz, specularStrength * reflectivity );
	#elif defined( ENVMAP_BLENDING_ADD )
		outgoingLight += envColor.xyz * specularStrength * reflectivity;
	#endif
#endif`,Hb=`#ifdef USE_ENVMAP
	uniform float envMapIntensity;
	uniform float flipEnvMap;
	uniform mat3 envMapRotation;
	#ifdef ENVMAP_TYPE_CUBE
		uniform samplerCube envMap;
	#else
		uniform sampler2D envMap;
	#endif
	
#endif`,Gb=`#ifdef USE_ENVMAP
	uniform float reflectivity;
	#if defined( USE_BUMPMAP ) || defined( USE_NORMALMAP ) || defined( PHONG ) || defined( LAMBERT )
		#define ENV_WORLDPOS
	#endif
	#ifdef ENV_WORLDPOS
		varying vec3 vWorldPosition;
		uniform float refractionRatio;
	#else
		varying vec3 vReflect;
	#endif
#endif`,Wb=`#ifdef USE_ENVMAP
	#if defined( USE_BUMPMAP ) || defined( USE_NORMALMAP ) || defined( PHONG ) || defined( LAMBERT )
		#define ENV_WORLDPOS
	#endif
	#ifdef ENV_WORLDPOS
		
		varying vec3 vWorldPosition;
	#else
		varying vec3 vReflect;
		uniform float refractionRatio;
	#endif
#endif`,qb=`#ifdef USE_ENVMAP
	#ifdef ENV_WORLDPOS
		vWorldPosition = worldPosition.xyz;
	#else
		vec3 cameraToVertex;
		if ( isOrthographic ) {
			cameraToVertex = normalize( vec3( - viewMatrix[ 0 ][ 2 ], - viewMatrix[ 1 ][ 2 ], - viewMatrix[ 2 ][ 2 ] ) );
		} else {
			cameraToVertex = normalize( worldPosition.xyz - cameraPosition );
		}
		vec3 worldNormal = inverseTransformDirection( transformedNormal, viewMatrix );
		#ifdef ENVMAP_MODE_REFLECTION
			vReflect = reflect( cameraToVertex, worldNormal );
		#else
			vReflect = refract( cameraToVertex, worldNormal, refractionRatio );
		#endif
	#endif
#endif`,Xb=`#ifdef USE_FOG
	vFogDepth = - mvPosition.z;
#endif`,jb=`#ifdef USE_FOG
	varying float vFogDepth;
#endif`,Yb=`#ifdef USE_FOG
	#ifdef FOG_EXP2
		float fogFactor = 1.0 - exp( - fogDensity * fogDensity * vFogDepth * vFogDepth );
	#else
		float fogFactor = smoothstep( fogNear, fogFar, vFogDepth );
	#endif
	gl_FragColor.rgb = mix( gl_FragColor.rgb, fogColor, fogFactor );
#endif`,Zb=`#ifdef USE_FOG
	uniform vec3 fogColor;
	varying float vFogDepth;
	#ifdef FOG_EXP2
		uniform float fogDensity;
	#else
		uniform float fogNear;
		uniform float fogFar;
	#endif
#endif`,Kb=`#ifdef USE_GRADIENTMAP
	uniform sampler2D gradientMap;
#endif
vec3 getGradientIrradiance( vec3 normal, vec3 lightDirection ) {
	float dotNL = dot( normal, lightDirection );
	vec2 coord = vec2( dotNL * 0.5 + 0.5, 0.0 );
	#ifdef USE_GRADIENTMAP
		return vec3( texture2D( gradientMap, coord ).r );
	#else
		vec2 fw = fwidth( coord ) * 0.5;
		return mix( vec3( 0.7 ), vec3( 1.0 ), smoothstep( 0.7 - fw.x, 0.7 + fw.x, coord.x ) );
	#endif
}`,Jb=`#ifdef USE_LIGHTMAP
	uniform sampler2D lightMap;
	uniform float lightMapIntensity;
#endif`,Qb=`LambertMaterial material;
material.diffuseColor = diffuseColor.rgb;
material.specularStrength = specularStrength;`,eS=`varying vec3 vViewPosition;
struct LambertMaterial {
	vec3 diffuseColor;
	float specularStrength;
};
void RE_Direct_Lambert( const in IncidentLight directLight, const in vec3 geometryPosition, const in vec3 geometryNormal, const in vec3 geometryViewDir, const in vec3 geometryClearcoatNormal, const in LambertMaterial material, inout ReflectedLight reflectedLight ) {
	float dotNL = saturate( dot( geometryNormal, directLight.direction ) );
	vec3 irradiance = dotNL * directLight.color;
	reflectedLight.directDiffuse += irradiance * BRDF_Lambert( material.diffuseColor );
}
void RE_IndirectDiffuse_Lambert( const in vec3 irradiance, const in vec3 geometryPosition, const in vec3 geometryNormal, const in vec3 geometryViewDir, const in vec3 geometryClearcoatNormal, const in LambertMaterial material, inout ReflectedLight reflectedLight ) {
	reflectedLight.indirectDiffuse += irradiance * BRDF_Lambert( material.diffuseColor );
}
#define RE_Direct				RE_Direct_Lambert
#define RE_IndirectDiffuse		RE_IndirectDiffuse_Lambert`,tS=`uniform bool receiveShadow;
uniform vec3 ambientLightColor;
#if defined( USE_LIGHT_PROBES )
	uniform vec3 lightProbe[ 9 ];
#endif
vec3 shGetIrradianceAt( in vec3 normal, in vec3 shCoefficients[ 9 ] ) {
	float x = normal.x, y = normal.y, z = normal.z;
	vec3 result = shCoefficients[ 0 ] * 0.886227;
	result += shCoefficients[ 1 ] * 2.0 * 0.511664 * y;
	result += shCoefficients[ 2 ] * 2.0 * 0.511664 * z;
	result += shCoefficients[ 3 ] * 2.0 * 0.511664 * x;
	result += shCoefficients[ 4 ] * 2.0 * 0.429043 * x * y;
	result += shCoefficients[ 5 ] * 2.0 * 0.429043 * y * z;
	result += shCoefficients[ 6 ] * ( 0.743125 * z * z - 0.247708 );
	result += shCoefficients[ 7 ] * 2.0 * 0.429043 * x * z;
	result += shCoefficients[ 8 ] * 0.429043 * ( x * x - y * y );
	return result;
}
vec3 getLightProbeIrradiance( const in vec3 lightProbe[ 9 ], const in vec3 normal ) {
	vec3 worldNormal = inverseTransformDirection( normal, viewMatrix );
	vec3 irradiance = shGetIrradianceAt( worldNormal, lightProbe );
	return irradiance;
}
vec3 getAmbientLightIrradiance( const in vec3 ambientLightColor ) {
	vec3 irradiance = ambientLightColor;
	return irradiance;
}
float getDistanceAttenuation( const in float lightDistance, const in float cutoffDistance, const in float decayExponent ) {
	float distanceFalloff = 1.0 / max( pow( lightDistance, decayExponent ), 0.01 );
	if ( cutoffDistance > 0.0 ) {
		distanceFalloff *= pow2( saturate( 1.0 - pow4( lightDistance / cutoffDistance ) ) );
	}
	return distanceFalloff;
}
float getSpotAttenuation( const in float coneCosine, const in float penumbraCosine, const in float angleCosine ) {
	return smoothstep( coneCosine, penumbraCosine, angleCosine );
}
#if NUM_DIR_LIGHTS > 0
	struct DirectionalLight {
		vec3 direction;
		vec3 color;
	};
	uniform DirectionalLight directionalLights[ NUM_DIR_LIGHTS ];
	void getDirectionalLightInfo( const in DirectionalLight directionalLight, out IncidentLight light ) {
		light.color = directionalLight.color;
		light.direction = directionalLight.direction;
		light.visible = true;
	}
#endif
#if NUM_POINT_LIGHTS > 0
	struct PointLight {
		vec3 position;
		vec3 color;
		float distance;
		float decay;
	};
	uniform PointLight pointLights[ NUM_POINT_LIGHTS ];
	void getPointLightInfo( const in PointLight pointLight, const in vec3 geometryPosition, out IncidentLight light ) {
		vec3 lVector = pointLight.position - geometryPosition;
		light.direction = normalize( lVector );
		float lightDistance = length( lVector );
		light.color = pointLight.color;
		light.color *= getDistanceAttenuation( lightDistance, pointLight.distance, pointLight.decay );
		light.visible = ( light.color != vec3( 0.0 ) );
	}
#endif
#if NUM_SPOT_LIGHTS > 0
	struct SpotLight {
		vec3 position;
		vec3 direction;
		vec3 color;
		float distance;
		float decay;
		float coneCos;
		float penumbraCos;
	};
	uniform SpotLight spotLights[ NUM_SPOT_LIGHTS ];
	void getSpotLightInfo( const in SpotLight spotLight, const in vec3 geometryPosition, out IncidentLight light ) {
		vec3 lVector = spotLight.position - geometryPosition;
		light.direction = normalize( lVector );
		float angleCos = dot( light.direction, spotLight.direction );
		float spotAttenuation = getSpotAttenuation( spotLight.coneCos, spotLight.penumbraCos, angleCos );
		if ( spotAttenuation > 0.0 ) {
			float lightDistance = length( lVector );
			light.color = spotLight.color * spotAttenuation;
			light.color *= getDistanceAttenuation( lightDistance, spotLight.distance, spotLight.decay );
			light.visible = ( light.color != vec3( 0.0 ) );
		} else {
			light.color = vec3( 0.0 );
			light.visible = false;
		}
	}
#endif
#if NUM_RECT_AREA_LIGHTS > 0
	struct RectAreaLight {
		vec3 color;
		vec3 position;
		vec3 halfWidth;
		vec3 halfHeight;
	};
	uniform sampler2D ltc_1;	uniform sampler2D ltc_2;
	uniform RectAreaLight rectAreaLights[ NUM_RECT_AREA_LIGHTS ];
#endif
#if NUM_HEMI_LIGHTS > 0
	struct HemisphereLight {
		vec3 direction;
		vec3 skyColor;
		vec3 groundColor;
	};
	uniform HemisphereLight hemisphereLights[ NUM_HEMI_LIGHTS ];
	vec3 getHemisphereLightIrradiance( const in HemisphereLight hemiLight, const in vec3 normal ) {
		float dotNL = dot( normal, hemiLight.direction );
		float hemiDiffuseWeight = 0.5 * dotNL + 0.5;
		vec3 irradiance = mix( hemiLight.groundColor, hemiLight.skyColor, hemiDiffuseWeight );
		return irradiance;
	}
#endif`,nS=`#ifdef USE_ENVMAP
	vec3 getIBLIrradiance( const in vec3 normal ) {
		#ifdef ENVMAP_TYPE_CUBE_UV
			vec3 worldNormal = inverseTransformDirection( normal, viewMatrix );
			vec4 envMapColor = textureCubeUV( envMap, envMapRotation * worldNormal, 1.0 );
			return PI * envMapColor.rgb * envMapIntensity;
		#else
			return vec3( 0.0 );
		#endif
	}
	vec3 getIBLRadiance( const in vec3 viewDir, const in vec3 normal, const in float roughness ) {
		#ifdef ENVMAP_TYPE_CUBE_UV
			vec3 reflectVec = reflect( - viewDir, normal );
			reflectVec = normalize( mix( reflectVec, normal, roughness * roughness) );
			reflectVec = inverseTransformDirection( reflectVec, viewMatrix );
			vec4 envMapColor = textureCubeUV( envMap, envMapRotation * reflectVec, roughness );
			return envMapColor.rgb * envMapIntensity;
		#else
			return vec3( 0.0 );
		#endif
	}
	#ifdef USE_ANISOTROPY
		vec3 getIBLAnisotropyRadiance( const in vec3 viewDir, const in vec3 normal, const in float roughness, const in vec3 bitangent, const in float anisotropy ) {
			#ifdef ENVMAP_TYPE_CUBE_UV
				vec3 bentNormal = cross( bitangent, viewDir );
				bentNormal = normalize( cross( bentNormal, bitangent ) );
				bentNormal = normalize( mix( bentNormal, normal, pow2( pow2( 1.0 - anisotropy * ( 1.0 - roughness ) ) ) ) );
				return getIBLRadiance( viewDir, bentNormal, roughness );
			#else
				return vec3( 0.0 );
			#endif
		}
	#endif
#endif`,iS=`ToonMaterial material;
material.diffuseColor = diffuseColor.rgb;`,rS=`varying vec3 vViewPosition;
struct ToonMaterial {
	vec3 diffuseColor;
};
void RE_Direct_Toon( const in IncidentLight directLight, const in vec3 geometryPosition, const in vec3 geometryNormal, const in vec3 geometryViewDir, const in vec3 geometryClearcoatNormal, const in ToonMaterial material, inout ReflectedLight reflectedLight ) {
	vec3 irradiance = getGradientIrradiance( geometryNormal, directLight.direction ) * directLight.color;
	reflectedLight.directDiffuse += irradiance * BRDF_Lambert( material.diffuseColor );
}
void RE_IndirectDiffuse_Toon( const in vec3 irradiance, const in vec3 geometryPosition, const in vec3 geometryNormal, const in vec3 geometryViewDir, const in vec3 geometryClearcoatNormal, const in ToonMaterial material, inout ReflectedLight reflectedLight ) {
	reflectedLight.indirectDiffuse += irradiance * BRDF_Lambert( material.diffuseColor );
}
#define RE_Direct				RE_Direct_Toon
#define RE_IndirectDiffuse		RE_IndirectDiffuse_Toon`,sS=`BlinnPhongMaterial material;
material.diffuseColor = diffuseColor.rgb;
material.specularColor = specular;
material.specularShininess = shininess;
material.specularStrength = specularStrength;`,oS=`varying vec3 vViewPosition;
struct BlinnPhongMaterial {
	vec3 diffuseColor;
	vec3 specularColor;
	float specularShininess;
	float specularStrength;
};
void RE_Direct_BlinnPhong( const in IncidentLight directLight, const in vec3 geometryPosition, const in vec3 geometryNormal, const in vec3 geometryViewDir, const in vec3 geometryClearcoatNormal, const in BlinnPhongMaterial material, inout ReflectedLight reflectedLight ) {
	float dotNL = saturate( dot( geometryNormal, directLight.direction ) );
	vec3 irradiance = dotNL * directLight.color;
	reflectedLight.directDiffuse += irradiance * BRDF_Lambert( material.diffuseColor );
	reflectedLight.directSpecular += irradiance * BRDF_BlinnPhong( directLight.direction, geometryViewDir, geometryNormal, material.specularColor, material.specularShininess ) * material.specularStrength;
}
void RE_IndirectDiffuse_BlinnPhong( const in vec3 irradiance, const in vec3 geometryPosition, const in vec3 geometryNormal, const in vec3 geometryViewDir, const in vec3 geometryClearcoatNormal, const in BlinnPhongMaterial material, inout ReflectedLight reflectedLight ) {
	reflectedLight.indirectDiffuse += irradiance * BRDF_Lambert( material.diffuseColor );
}
#define RE_Direct				RE_Direct_BlinnPhong
#define RE_IndirectDiffuse		RE_IndirectDiffuse_BlinnPhong`,aS=`PhysicalMaterial material;
material.diffuseColor = diffuseColor.rgb * ( 1.0 - metalnessFactor );
vec3 dxy = max( abs( dFdx( nonPerturbedNormal ) ), abs( dFdy( nonPerturbedNormal ) ) );
float geometryRoughness = max( max( dxy.x, dxy.y ), dxy.z );
material.roughness = max( roughnessFactor, 0.0525 );material.roughness += geometryRoughness;
material.roughness = min( material.roughness, 1.0 );
#ifdef IOR
	material.ior = ior;
	#ifdef USE_SPECULAR
		float specularIntensityFactor = specularIntensity;
		vec3 specularColorFactor = specularColor;
		#ifdef USE_SPECULAR_COLORMAP
			specularColorFactor *= texture2D( specularColorMap, vSpecularColorMapUv ).rgb;
		#endif
		#ifdef USE_SPECULAR_INTENSITYMAP
			specularIntensityFactor *= texture2D( specularIntensityMap, vSpecularIntensityMapUv ).a;
		#endif
		material.specularF90 = mix( specularIntensityFactor, 1.0, metalnessFactor );
	#else
		float specularIntensityFactor = 1.0;
		vec3 specularColorFactor = vec3( 1.0 );
		material.specularF90 = 1.0;
	#endif
	material.specularColor = mix( min( pow2( ( material.ior - 1.0 ) / ( material.ior + 1.0 ) ) * specularColorFactor, vec3( 1.0 ) ) * specularIntensityFactor, diffuseColor.rgb, metalnessFactor );
#else
	material.specularColor = mix( vec3( 0.04 ), diffuseColor.rgb, metalnessFactor );
	material.specularF90 = 1.0;
#endif
#ifdef USE_CLEARCOAT
	material.clearcoat = clearcoat;
	material.clearcoatRoughness = clearcoatRoughness;
	material.clearcoatF0 = vec3( 0.04 );
	material.clearcoatF90 = 1.0;
	#ifdef USE_CLEARCOATMAP
		material.clearcoat *= texture2D( clearcoatMap, vClearcoatMapUv ).x;
	#endif
	#ifdef USE_CLEARCOAT_ROUGHNESSMAP
		material.clearcoatRoughness *= texture2D( clearcoatRoughnessMap, vClearcoatRoughnessMapUv ).y;
	#endif
	material.clearcoat = saturate( material.clearcoat );	material.clearcoatRoughness = max( material.clearcoatRoughness, 0.0525 );
	material.clearcoatRoughness += geometryRoughness;
	material.clearcoatRoughness = min( material.clearcoatRoughness, 1.0 );
#endif
#ifdef USE_DISPERSION
	material.dispersion = dispersion;
#endif
#ifdef USE_IRIDESCENCE
	material.iridescence = iridescence;
	material.iridescenceIOR = iridescenceIOR;
	#ifdef USE_IRIDESCENCEMAP
		material.iridescence *= texture2D( iridescenceMap, vIridescenceMapUv ).r;
	#endif
	#ifdef USE_IRIDESCENCE_THICKNESSMAP
		material.iridescenceThickness = (iridescenceThicknessMaximum - iridescenceThicknessMinimum) * texture2D( iridescenceThicknessMap, vIridescenceThicknessMapUv ).g + iridescenceThicknessMinimum;
	#else
		material.iridescenceThickness = iridescenceThicknessMaximum;
	#endif
#endif
#ifdef USE_SHEEN
	material.sheenColor = sheenColor;
	#ifdef USE_SHEEN_COLORMAP
		material.sheenColor *= texture2D( sheenColorMap, vSheenColorMapUv ).rgb;
	#endif
	material.sheenRoughness = clamp( sheenRoughness, 0.07, 1.0 );
	#ifdef USE_SHEEN_ROUGHNESSMAP
		material.sheenRoughness *= texture2D( sheenRoughnessMap, vSheenRoughnessMapUv ).a;
	#endif
#endif
#ifdef USE_ANISOTROPY
	#ifdef USE_ANISOTROPYMAP
		mat2 anisotropyMat = mat2( anisotropyVector.x, anisotropyVector.y, - anisotropyVector.y, anisotropyVector.x );
		vec3 anisotropyPolar = texture2D( anisotropyMap, vAnisotropyMapUv ).rgb;
		vec2 anisotropyV = anisotropyMat * normalize( 2.0 * anisotropyPolar.rg - vec2( 1.0 ) ) * anisotropyPolar.b;
	#else
		vec2 anisotropyV = anisotropyVector;
	#endif
	material.anisotropy = length( anisotropyV );
	if( material.anisotropy == 0.0 ) {
		anisotropyV = vec2( 1.0, 0.0 );
	} else {
		anisotropyV /= material.anisotropy;
		material.anisotropy = saturate( material.anisotropy );
	}
	material.alphaT = mix( pow2( material.roughness ), 1.0, pow2( material.anisotropy ) );
	material.anisotropyT = tbn[ 0 ] * anisotropyV.x + tbn[ 1 ] * anisotropyV.y;
	material.anisotropyB = tbn[ 1 ] * anisotropyV.x - tbn[ 0 ] * anisotropyV.y;
#endif`,cS=`struct PhysicalMaterial {
	vec3 diffuseColor;
	float roughness;
	vec3 specularColor;
	float specularF90;
	float dispersion;
	#ifdef USE_CLEARCOAT
		float clearcoat;
		float clearcoatRoughness;
		vec3 clearcoatF0;
		float clearcoatF90;
	#endif
	#ifdef USE_IRIDESCENCE
		float iridescence;
		float iridescenceIOR;
		float iridescenceThickness;
		vec3 iridescenceFresnel;
		vec3 iridescenceF0;
	#endif
	#ifdef USE_SHEEN
		vec3 sheenColor;
		float sheenRoughness;
	#endif
	#ifdef IOR
		float ior;
	#endif
	#ifdef USE_TRANSMISSION
		float transmission;
		float transmissionAlpha;
		float thickness;
		float attenuationDistance;
		vec3 attenuationColor;
	#endif
	#ifdef USE_ANISOTROPY
		float anisotropy;
		float alphaT;
		vec3 anisotropyT;
		vec3 anisotropyB;
	#endif
};
vec3 clearcoatSpecularDirect = vec3( 0.0 );
vec3 clearcoatSpecularIndirect = vec3( 0.0 );
vec3 sheenSpecularDirect = vec3( 0.0 );
vec3 sheenSpecularIndirect = vec3(0.0 );
vec3 Schlick_to_F0( const in vec3 f, const in float f90, const in float dotVH ) {
    float x = clamp( 1.0 - dotVH, 0.0, 1.0 );
    float x2 = x * x;
    float x5 = clamp( x * x2 * x2, 0.0, 0.9999 );
    return ( f - vec3( f90 ) * x5 ) / ( 1.0 - x5 );
}
float V_GGX_SmithCorrelated( const in float alpha, const in float dotNL, const in float dotNV ) {
	float a2 = pow2( alpha );
	float gv = dotNL * sqrt( a2 + ( 1.0 - a2 ) * pow2( dotNV ) );
	float gl = dotNV * sqrt( a2 + ( 1.0 - a2 ) * pow2( dotNL ) );
	return 0.5 / max( gv + gl, EPSILON );
}
float D_GGX( const in float alpha, const in float dotNH ) {
	float a2 = pow2( alpha );
	float denom = pow2( dotNH ) * ( a2 - 1.0 ) + 1.0;
	return RECIPROCAL_PI * a2 / pow2( denom );
}
#ifdef USE_ANISOTROPY
	float V_GGX_SmithCorrelated_Anisotropic( const in float alphaT, const in float alphaB, const in float dotTV, const in float dotBV, const in float dotTL, const in float dotBL, const in float dotNV, const in float dotNL ) {
		float gv = dotNL * length( vec3( alphaT * dotTV, alphaB * dotBV, dotNV ) );
		float gl = dotNV * length( vec3( alphaT * dotTL, alphaB * dotBL, dotNL ) );
		float v = 0.5 / ( gv + gl );
		return saturate(v);
	}
	float D_GGX_Anisotropic( const in float alphaT, const in float alphaB, const in float dotNH, const in float dotTH, const in float dotBH ) {
		float a2 = alphaT * alphaB;
		highp vec3 v = vec3( alphaB * dotTH, alphaT * dotBH, a2 * dotNH );
		highp float v2 = dot( v, v );
		float w2 = a2 / v2;
		return RECIPROCAL_PI * a2 * pow2 ( w2 );
	}
#endif
#ifdef USE_CLEARCOAT
	vec3 BRDF_GGX_Clearcoat( const in vec3 lightDir, const in vec3 viewDir, const in vec3 normal, const in PhysicalMaterial material) {
		vec3 f0 = material.clearcoatF0;
		float f90 = material.clearcoatF90;
		float roughness = material.clearcoatRoughness;
		float alpha = pow2( roughness );
		vec3 halfDir = normalize( lightDir + viewDir );
		float dotNL = saturate( dot( normal, lightDir ) );
		float dotNV = saturate( dot( normal, viewDir ) );
		float dotNH = saturate( dot( normal, halfDir ) );
		float dotVH = saturate( dot( viewDir, halfDir ) );
		vec3 F = F_Schlick( f0, f90, dotVH );
		float V = V_GGX_SmithCorrelated( alpha, dotNL, dotNV );
		float D = D_GGX( alpha, dotNH );
		return F * ( V * D );
	}
#endif
vec3 BRDF_GGX( const in vec3 lightDir, const in vec3 viewDir, const in vec3 normal, const in PhysicalMaterial material ) {
	vec3 f0 = material.specularColor;
	float f90 = material.specularF90;
	float roughness = material.roughness;
	float alpha = pow2( roughness );
	vec3 halfDir = normalize( lightDir + viewDir );
	float dotNL = saturate( dot( normal, lightDir ) );
	float dotNV = saturate( dot( normal, viewDir ) );
	float dotNH = saturate( dot( normal, halfDir ) );
	float dotVH = saturate( dot( viewDir, halfDir ) );
	vec3 F = F_Schlick( f0, f90, dotVH );
	#ifdef USE_IRIDESCENCE
		F = mix( F, material.iridescenceFresnel, material.iridescence );
	#endif
	#ifdef USE_ANISOTROPY
		float dotTL = dot( material.anisotropyT, lightDir );
		float dotTV = dot( material.anisotropyT, viewDir );
		float dotTH = dot( material.anisotropyT, halfDir );
		float dotBL = dot( material.anisotropyB, lightDir );
		float dotBV = dot( material.anisotropyB, viewDir );
		float dotBH = dot( material.anisotropyB, halfDir );
		float V = V_GGX_SmithCorrelated_Anisotropic( material.alphaT, alpha, dotTV, dotBV, dotTL, dotBL, dotNV, dotNL );
		float D = D_GGX_Anisotropic( material.alphaT, alpha, dotNH, dotTH, dotBH );
	#else
		float V = V_GGX_SmithCorrelated( alpha, dotNL, dotNV );
		float D = D_GGX( alpha, dotNH );
	#endif
	return F * ( V * D );
}
vec2 LTC_Uv( const in vec3 N, const in vec3 V, const in float roughness ) {
	const float LUT_SIZE = 64.0;
	const float LUT_SCALE = ( LUT_SIZE - 1.0 ) / LUT_SIZE;
	const float LUT_BIAS = 0.5 / LUT_SIZE;
	float dotNV = saturate( dot( N, V ) );
	vec2 uv = vec2( roughness, sqrt( 1.0 - dotNV ) );
	uv = uv * LUT_SCALE + LUT_BIAS;
	return uv;
}
float LTC_ClippedSphereFormFactor( const in vec3 f ) {
	float l = length( f );
	return max( ( l * l + f.z ) / ( l + 1.0 ), 0.0 );
}
vec3 LTC_EdgeVectorFormFactor( const in vec3 v1, const in vec3 v2 ) {
	float x = dot( v1, v2 );
	float y = abs( x );
	float a = 0.8543985 + ( 0.4965155 + 0.0145206 * y ) * y;
	float b = 3.4175940 + ( 4.1616724 + y ) * y;
	float v = a / b;
	float theta_sintheta = ( x > 0.0 ) ? v : 0.5 * inversesqrt( max( 1.0 - x * x, 1e-7 ) ) - v;
	return cross( v1, v2 ) * theta_sintheta;
}
vec3 LTC_Evaluate( const in vec3 N, const in vec3 V, const in vec3 P, const in mat3 mInv, const in vec3 rectCoords[ 4 ] ) {
	vec3 v1 = rectCoords[ 1 ] - rectCoords[ 0 ];
	vec3 v2 = rectCoords[ 3 ] - rectCoords[ 0 ];
	vec3 lightNormal = cross( v1, v2 );
	if( dot( lightNormal, P - rectCoords[ 0 ] ) < 0.0 ) return vec3( 0.0 );
	vec3 T1, T2;
	T1 = normalize( V - N * dot( V, N ) );
	T2 = - cross( N, T1 );
	mat3 mat = mInv * transposeMat3( mat3( T1, T2, N ) );
	vec3 coords[ 4 ];
	coords[ 0 ] = mat * ( rectCoords[ 0 ] - P );
	coords[ 1 ] = mat * ( rectCoords[ 1 ] - P );
	coords[ 2 ] = mat * ( rectCoords[ 2 ] - P );
	coords[ 3 ] = mat * ( rectCoords[ 3 ] - P );
	coords[ 0 ] = normalize( coords[ 0 ] );
	coords[ 1 ] = normalize( coords[ 1 ] );
	coords[ 2 ] = normalize( coords[ 2 ] );
	coords[ 3 ] = normalize( coords[ 3 ] );
	vec3 vectorFormFactor = vec3( 0.0 );
	vectorFormFactor += LTC_EdgeVectorFormFactor( coords[ 0 ], coords[ 1 ] );
	vectorFormFactor += LTC_EdgeVectorFormFactor( coords[ 1 ], coords[ 2 ] );
	vectorFormFactor += LTC_EdgeVectorFormFactor( coords[ 2 ], coords[ 3 ] );
	vectorFormFactor += LTC_EdgeVectorFormFactor( coords[ 3 ], coords[ 0 ] );
	float result = LTC_ClippedSphereFormFactor( vectorFormFactor );
	return vec3( result );
}
#if defined( USE_SHEEN )
float D_Charlie( float roughness, float dotNH ) {
	float alpha = pow2( roughness );
	float invAlpha = 1.0 / alpha;
	float cos2h = dotNH * dotNH;
	float sin2h = max( 1.0 - cos2h, 0.0078125 );
	return ( 2.0 + invAlpha ) * pow( sin2h, invAlpha * 0.5 ) / ( 2.0 * PI );
}
float V_Neubelt( float dotNV, float dotNL ) {
	return saturate( 1.0 / ( 4.0 * ( dotNL + dotNV - dotNL * dotNV ) ) );
}
vec3 BRDF_Sheen( const in vec3 lightDir, const in vec3 viewDir, const in vec3 normal, vec3 sheenColor, const in float sheenRoughness ) {
	vec3 halfDir = normalize( lightDir + viewDir );
	float dotNL = saturate( dot( normal, lightDir ) );
	float dotNV = saturate( dot( normal, viewDir ) );
	float dotNH = saturate( dot( normal, halfDir ) );
	float D = D_Charlie( sheenRoughness, dotNH );
	float V = V_Neubelt( dotNV, dotNL );
	return sheenColor * ( D * V );
}
#endif
float IBLSheenBRDF( const in vec3 normal, const in vec3 viewDir, const in float roughness ) {
	float dotNV = saturate( dot( normal, viewDir ) );
	float r2 = roughness * roughness;
	float a = roughness < 0.25 ? -339.2 * r2 + 161.4 * roughness - 25.9 : -8.48 * r2 + 14.3 * roughness - 9.95;
	float b = roughness < 0.25 ? 44.0 * r2 - 23.7 * roughness + 3.26 : 1.97 * r2 - 3.27 * roughness + 0.72;
	float DG = exp( a * dotNV + b ) + ( roughness < 0.25 ? 0.0 : 0.1 * ( roughness - 0.25 ) );
	return saturate( DG * RECIPROCAL_PI );
}
vec2 DFGApprox( const in vec3 normal, const in vec3 viewDir, const in float roughness ) {
	float dotNV = saturate( dot( normal, viewDir ) );
	const vec4 c0 = vec4( - 1, - 0.0275, - 0.572, 0.022 );
	const vec4 c1 = vec4( 1, 0.0425, 1.04, - 0.04 );
	vec4 r = roughness * c0 + c1;
	float a004 = min( r.x * r.x, exp2( - 9.28 * dotNV ) ) * r.x + r.y;
	vec2 fab = vec2( - 1.04, 1.04 ) * a004 + r.zw;
	return fab;
}
vec3 EnvironmentBRDF( const in vec3 normal, const in vec3 viewDir, const in vec3 specularColor, const in float specularF90, const in float roughness ) {
	vec2 fab = DFGApprox( normal, viewDir, roughness );
	return specularColor * fab.x + specularF90 * fab.y;
}
#ifdef USE_IRIDESCENCE
void computeMultiscatteringIridescence( const in vec3 normal, const in vec3 viewDir, const in vec3 specularColor, const in float specularF90, const in float iridescence, const in vec3 iridescenceF0, const in float roughness, inout vec3 singleScatter, inout vec3 multiScatter ) {
#else
void computeMultiscattering( const in vec3 normal, const in vec3 viewDir, const in vec3 specularColor, const in float specularF90, const in float roughness, inout vec3 singleScatter, inout vec3 multiScatter ) {
#endif
	vec2 fab = DFGApprox( normal, viewDir, roughness );
	#ifdef USE_IRIDESCENCE
		vec3 Fr = mix( specularColor, iridescenceF0, iridescence );
	#else
		vec3 Fr = specularColor;
	#endif
	vec3 FssEss = Fr * fab.x + specularF90 * fab.y;
	float Ess = fab.x + fab.y;
	float Ems = 1.0 - Ess;
	vec3 Favg = Fr + ( 1.0 - Fr ) * 0.047619;	vec3 Fms = FssEss * Favg / ( 1.0 - Ems * Favg );
	singleScatter += FssEss;
	multiScatter += Fms * Ems;
}
#if NUM_RECT_AREA_LIGHTS > 0
	void RE_Direct_RectArea_Physical( const in RectAreaLight rectAreaLight, const in vec3 geometryPosition, const in vec3 geometryNormal, const in vec3 geometryViewDir, const in vec3 geometryClearcoatNormal, const in PhysicalMaterial material, inout ReflectedLight reflectedLight ) {
		vec3 normal = geometryNormal;
		vec3 viewDir = geometryViewDir;
		vec3 position = geometryPosition;
		vec3 lightPos = rectAreaLight.position;
		vec3 halfWidth = rectAreaLight.halfWidth;
		vec3 halfHeight = rectAreaLight.halfHeight;
		vec3 lightColor = rectAreaLight.color;
		float roughness = material.roughness;
		vec3 rectCoords[ 4 ];
		rectCoords[ 0 ] = lightPos + halfWidth - halfHeight;		rectCoords[ 1 ] = lightPos - halfWidth - halfHeight;
		rectCoords[ 2 ] = lightPos - halfWidth + halfHeight;
		rectCoords[ 3 ] = lightPos + halfWidth + halfHeight;
		vec2 uv = LTC_Uv( normal, viewDir, roughness );
		vec4 t1 = texture2D( ltc_1, uv );
		vec4 t2 = texture2D( ltc_2, uv );
		mat3 mInv = mat3(
			vec3( t1.x, 0, t1.y ),
			vec3(    0, 1,    0 ),
			vec3( t1.z, 0, t1.w )
		);
		vec3 fresnel = ( material.specularColor * t2.x + ( vec3( 1.0 ) - material.specularColor ) * t2.y );
		reflectedLight.directSpecular += lightColor * fresnel * LTC_Evaluate( normal, viewDir, position, mInv, rectCoords );
		reflectedLight.directDiffuse += lightColor * material.diffuseColor * LTC_Evaluate( normal, viewDir, position, mat3( 1.0 ), rectCoords );
	}
#endif
void RE_Direct_Physical( const in IncidentLight directLight, const in vec3 geometryPosition, const in vec3 geometryNormal, const in vec3 geometryViewDir, const in vec3 geometryClearcoatNormal, const in PhysicalMaterial material, inout ReflectedLight reflectedLight ) {
	float dotNL = saturate( dot( geometryNormal, directLight.direction ) );
	vec3 irradiance = dotNL * directLight.color;
	#ifdef USE_CLEARCOAT
		float dotNLcc = saturate( dot( geometryClearcoatNormal, directLight.direction ) );
		vec3 ccIrradiance = dotNLcc * directLight.color;
		clearcoatSpecularDirect += ccIrradiance * BRDF_GGX_Clearcoat( directLight.direction, geometryViewDir, geometryClearcoatNormal, material );
	#endif
	#ifdef USE_SHEEN
		sheenSpecularDirect += irradiance * BRDF_Sheen( directLight.direction, geometryViewDir, geometryNormal, material.sheenColor, material.sheenRoughness );
	#endif
	reflectedLight.directSpecular += irradiance * BRDF_GGX( directLight.direction, geometryViewDir, geometryNormal, material );
	reflectedLight.directDiffuse += irradiance * BRDF_Lambert( material.diffuseColor );
}
void RE_IndirectDiffuse_Physical( const in vec3 irradiance, const in vec3 geometryPosition, const in vec3 geometryNormal, const in vec3 geometryViewDir, const in vec3 geometryClearcoatNormal, const in PhysicalMaterial material, inout ReflectedLight reflectedLight ) {
	reflectedLight.indirectDiffuse += irradiance * BRDF_Lambert( material.diffuseColor );
}
void RE_IndirectSpecular_Physical( const in vec3 radiance, const in vec3 irradiance, const in vec3 clearcoatRadiance, const in vec3 geometryPosition, const in vec3 geometryNormal, const in vec3 geometryViewDir, const in vec3 geometryClearcoatNormal, const in PhysicalMaterial material, inout ReflectedLight reflectedLight) {
	#ifdef USE_CLEARCOAT
		clearcoatSpecularIndirect += clearcoatRadiance * EnvironmentBRDF( geometryClearcoatNormal, geometryViewDir, material.clearcoatF0, material.clearcoatF90, material.clearcoatRoughness );
	#endif
	#ifdef USE_SHEEN
		sheenSpecularIndirect += irradiance * material.sheenColor * IBLSheenBRDF( geometryNormal, geometryViewDir, material.sheenRoughness );
	#endif
	vec3 singleScattering = vec3( 0.0 );
	vec3 multiScattering = vec3( 0.0 );
	vec3 cosineWeightedIrradiance = irradiance * RECIPROCAL_PI;
	#ifdef USE_IRIDESCENCE
		computeMultiscatteringIridescence( geometryNormal, geometryViewDir, material.specularColor, material.specularF90, material.iridescence, material.iridescenceFresnel, material.roughness, singleScattering, multiScattering );
	#else
		computeMultiscattering( geometryNormal, geometryViewDir, material.specularColor, material.specularF90, material.roughness, singleScattering, multiScattering );
	#endif
	vec3 totalScattering = singleScattering + multiScattering;
	vec3 diffuse = material.diffuseColor * ( 1.0 - max( max( totalScattering.r, totalScattering.g ), totalScattering.b ) );
	reflectedLight.indirectSpecular += radiance * singleScattering;
	reflectedLight.indirectSpecular += multiScattering * cosineWeightedIrradiance;
	reflectedLight.indirectDiffuse += diffuse * cosineWeightedIrradiance;
}
#define RE_Direct				RE_Direct_Physical
#define RE_Direct_RectArea		RE_Direct_RectArea_Physical
#define RE_IndirectDiffuse		RE_IndirectDiffuse_Physical
#define RE_IndirectSpecular		RE_IndirectSpecular_Physical
float computeSpecularOcclusion( const in float dotNV, const in float ambientOcclusion, const in float roughness ) {
	return saturate( pow( dotNV + ambientOcclusion, exp2( - 16.0 * roughness - 1.0 ) ) - 1.0 + ambientOcclusion );
}`,lS=`
vec3 geometryPosition = - vViewPosition;
vec3 geometryNormal = normal;
vec3 geometryViewDir = ( isOrthographic ) ? vec3( 0, 0, 1 ) : normalize( vViewPosition );
vec3 geometryClearcoatNormal = vec3( 0.0 );
#ifdef USE_CLEARCOAT
	geometryClearcoatNormal = clearcoatNormal;
#endif
#ifdef USE_IRIDESCENCE
	float dotNVi = saturate( dot( normal, geometryViewDir ) );
	if ( material.iridescenceThickness == 0.0 ) {
		material.iridescence = 0.0;
	} else {
		material.iridescence = saturate( material.iridescence );
	}
	if ( material.iridescence > 0.0 ) {
		material.iridescenceFresnel = evalIridescence( 1.0, material.iridescenceIOR, dotNVi, material.iridescenceThickness, material.specularColor );
		material.iridescenceF0 = Schlick_to_F0( material.iridescenceFresnel, 1.0, dotNVi );
	}
#endif
IncidentLight directLight;
#if ( NUM_POINT_LIGHTS > 0 ) && defined( RE_Direct )
	PointLight pointLight;
	#if defined( USE_SHADOWMAP ) && NUM_POINT_LIGHT_SHADOWS > 0
	PointLightShadow pointLightShadow;
	#endif
	#pragma unroll_loop_start
	for ( int i = 0; i < NUM_POINT_LIGHTS; i ++ ) {
		pointLight = pointLights[ i ];
		getPointLightInfo( pointLight, geometryPosition, directLight );
		#if defined( USE_SHADOWMAP ) && ( UNROLLED_LOOP_INDEX < NUM_POINT_LIGHT_SHADOWS )
		pointLightShadow = pointLightShadows[ i ];
		directLight.color *= ( directLight.visible && receiveShadow ) ? getPointShadow( pointShadowMap[ i ], pointLightShadow.shadowMapSize, pointLightShadow.shadowIntensity, pointLightShadow.shadowBias, pointLightShadow.shadowRadius, vPointShadowCoord[ i ], pointLightShadow.shadowCameraNear, pointLightShadow.shadowCameraFar ) : 1.0;
		#endif
		RE_Direct( directLight, geometryPosition, geometryNormal, geometryViewDir, geometryClearcoatNormal, material, reflectedLight );
	}
	#pragma unroll_loop_end
#endif
#if ( NUM_SPOT_LIGHTS > 0 ) && defined( RE_Direct )
	SpotLight spotLight;
	vec4 spotColor;
	vec3 spotLightCoord;
	bool inSpotLightMap;
	#if defined( USE_SHADOWMAP ) && NUM_SPOT_LIGHT_SHADOWS > 0
	SpotLightShadow spotLightShadow;
	#endif
	#pragma unroll_loop_start
	for ( int i = 0; i < NUM_SPOT_LIGHTS; i ++ ) {
		spotLight = spotLights[ i ];
		getSpotLightInfo( spotLight, geometryPosition, directLight );
		#if ( UNROLLED_LOOP_INDEX < NUM_SPOT_LIGHT_SHADOWS_WITH_MAPS )
		#define SPOT_LIGHT_MAP_INDEX UNROLLED_LOOP_INDEX
		#elif ( UNROLLED_LOOP_INDEX < NUM_SPOT_LIGHT_SHADOWS )
		#define SPOT_LIGHT_MAP_INDEX NUM_SPOT_LIGHT_MAPS
		#else
		#define SPOT_LIGHT_MAP_INDEX ( UNROLLED_LOOP_INDEX - NUM_SPOT_LIGHT_SHADOWS + NUM_SPOT_LIGHT_SHADOWS_WITH_MAPS )
		#endif
		#if ( SPOT_LIGHT_MAP_INDEX < NUM_SPOT_LIGHT_MAPS )
			spotLightCoord = vSpotLightCoord[ i ].xyz / vSpotLightCoord[ i ].w;
			inSpotLightMap = all( lessThan( abs( spotLightCoord * 2. - 1. ), vec3( 1.0 ) ) );
			spotColor = texture2D( spotLightMap[ SPOT_LIGHT_MAP_INDEX ], spotLightCoord.xy );
			directLight.color = inSpotLightMap ? directLight.color * spotColor.rgb : directLight.color;
		#endif
		#undef SPOT_LIGHT_MAP_INDEX
		#if defined( USE_SHADOWMAP ) && ( UNROLLED_LOOP_INDEX < NUM_SPOT_LIGHT_SHADOWS )
		spotLightShadow = spotLightShadows[ i ];
		directLight.color *= ( directLight.visible && receiveShadow ) ? getShadow( spotShadowMap[ i ], spotLightShadow.shadowMapSize, spotLightShadow.shadowIntensity, spotLightShadow.shadowBias, spotLightShadow.shadowRadius, vSpotLightCoord[ i ] ) : 1.0;
		#endif
		RE_Direct( directLight, geometryPosition, geometryNormal, geometryViewDir, geometryClearcoatNormal, material, reflectedLight );
	}
	#pragma unroll_loop_end
#endif
#if ( NUM_DIR_LIGHTS > 0 ) && defined( RE_Direct )
	DirectionalLight directionalLight;
	#if defined( USE_SHADOWMAP ) && NUM_DIR_LIGHT_SHADOWS > 0
	DirectionalLightShadow directionalLightShadow;
	#endif
	#pragma unroll_loop_start
	for ( int i = 0; i < NUM_DIR_LIGHTS; i ++ ) {
		directionalLight = directionalLights[ i ];
		getDirectionalLightInfo( directionalLight, directLight );
		#if defined( USE_SHADOWMAP ) && ( UNROLLED_LOOP_INDEX < NUM_DIR_LIGHT_SHADOWS )
		directionalLightShadow = directionalLightShadows[ i ];
		directLight.color *= ( directLight.visible && receiveShadow ) ? getShadow( directionalShadowMap[ i ], directionalLightShadow.shadowMapSize, directionalLightShadow.shadowIntensity, directionalLightShadow.shadowBias, directionalLightShadow.shadowRadius, vDirectionalShadowCoord[ i ] ) : 1.0;
		#endif
		RE_Direct( directLight, geometryPosition, geometryNormal, geometryViewDir, geometryClearcoatNormal, material, reflectedLight );
	}
	#pragma unroll_loop_end
#endif
#if ( NUM_RECT_AREA_LIGHTS > 0 ) && defined( RE_Direct_RectArea )
	RectAreaLight rectAreaLight;
	#pragma unroll_loop_start
	for ( int i = 0; i < NUM_RECT_AREA_LIGHTS; i ++ ) {
		rectAreaLight = rectAreaLights[ i ];
		RE_Direct_RectArea( rectAreaLight, geometryPosition, geometryNormal, geometryViewDir, geometryClearcoatNormal, material, reflectedLight );
	}
	#pragma unroll_loop_end
#endif
#if defined( RE_IndirectDiffuse )
	vec3 iblIrradiance = vec3( 0.0 );
	vec3 irradiance = getAmbientLightIrradiance( ambientLightColor );
	#if defined( USE_LIGHT_PROBES )
		irradiance += getLightProbeIrradiance( lightProbe, geometryNormal );
	#endif
	#if ( NUM_HEMI_LIGHTS > 0 )
		#pragma unroll_loop_start
		for ( int i = 0; i < NUM_HEMI_LIGHTS; i ++ ) {
			irradiance += getHemisphereLightIrradiance( hemisphereLights[ i ], geometryNormal );
		}
		#pragma unroll_loop_end
	#endif
#endif
#if defined( RE_IndirectSpecular )
	vec3 radiance = vec3( 0.0 );
	vec3 clearcoatRadiance = vec3( 0.0 );
#endif`,uS=`#if defined( RE_IndirectDiffuse )
	#ifdef USE_LIGHTMAP
		vec4 lightMapTexel = texture2D( lightMap, vLightMapUv );
		vec3 lightMapIrradiance = lightMapTexel.rgb * lightMapIntensity;
		irradiance += lightMapIrradiance;
	#endif
	#if defined( USE_ENVMAP ) && defined( STANDARD ) && defined( ENVMAP_TYPE_CUBE_UV )
		iblIrradiance += getIBLIrradiance( geometryNormal );
	#endif
#endif
#if defined( USE_ENVMAP ) && defined( RE_IndirectSpecular )
	#ifdef USE_ANISOTROPY
		radiance += getIBLAnisotropyRadiance( geometryViewDir, geometryNormal, material.roughness, material.anisotropyB, material.anisotropy );
	#else
		radiance += getIBLRadiance( geometryViewDir, geometryNormal, material.roughness );
	#endif
	#ifdef USE_CLEARCOAT
		clearcoatRadiance += getIBLRadiance( geometryViewDir, geometryClearcoatNormal, material.clearcoatRoughness );
	#endif
#endif`,hS=`#if defined( RE_IndirectDiffuse )
	RE_IndirectDiffuse( irradiance, geometryPosition, geometryNormal, geometryViewDir, geometryClearcoatNormal, material, reflectedLight );
#endif
#if defined( RE_IndirectSpecular )
	RE_IndirectSpecular( radiance, iblIrradiance, clearcoatRadiance, geometryPosition, geometryNormal, geometryViewDir, geometryClearcoatNormal, material, reflectedLight );
#endif`,dS=`#if defined( USE_LOGARITHMIC_DEPTH_BUFFER )
	gl_FragDepth = vIsPerspective == 0.0 ? gl_FragCoord.z : log2( vFragDepth ) * logDepthBufFC * 0.5;
#endif`,fS=`#if defined( USE_LOGARITHMIC_DEPTH_BUFFER )
	uniform float logDepthBufFC;
	varying float vFragDepth;
	varying float vIsPerspective;
#endif`,pS=`#ifdef USE_LOGARITHMIC_DEPTH_BUFFER
	varying float vFragDepth;
	varying float vIsPerspective;
#endif`,mS=`#ifdef USE_LOGARITHMIC_DEPTH_BUFFER
	vFragDepth = 1.0 + gl_Position.w;
	vIsPerspective = float( isPerspectiveMatrix( projectionMatrix ) );
#endif`,gS=`#ifdef USE_MAP
	vec4 sampledDiffuseColor = texture2D( map, vMapUv );
	#ifdef DECODE_VIDEO_TEXTURE
		sampledDiffuseColor = sRGBTransferEOTF( sampledDiffuseColor );
	#endif
	diffuseColor *= sampledDiffuseColor;
#endif`,_S=`#ifdef USE_MAP
	uniform sampler2D map;
#endif`,yS=`#if defined( USE_MAP ) || defined( USE_ALPHAMAP )
	#if defined( USE_POINTS_UV )
		vec2 uv = vUv;
	#else
		vec2 uv = ( uvTransform * vec3( gl_PointCoord.x, 1.0 - gl_PointCoord.y, 1 ) ).xy;
	#endif
#endif
#ifdef USE_MAP
	diffuseColor *= texture2D( map, uv );
#endif
#ifdef USE_ALPHAMAP
	diffuseColor.a *= texture2D( alphaMap, uv ).g;
#endif`,vS=`#if defined( USE_POINTS_UV )
	varying vec2 vUv;
#else
	#if defined( USE_MAP ) || defined( USE_ALPHAMAP )
		uniform mat3 uvTransform;
	#endif
#endif
#ifdef USE_MAP
	uniform sampler2D map;
#endif
#ifdef USE_ALPHAMAP
	uniform sampler2D alphaMap;
#endif`,xS=`float metalnessFactor = metalness;
#ifdef USE_METALNESSMAP
	vec4 texelMetalness = texture2D( metalnessMap, vMetalnessMapUv );
	metalnessFactor *= texelMetalness.b;
#endif`,bS=`#ifdef USE_METALNESSMAP
	uniform sampler2D metalnessMap;
#endif`,SS=`#ifdef USE_INSTANCING_MORPH
	float morphTargetInfluences[ MORPHTARGETS_COUNT ];
	float morphTargetBaseInfluence = texelFetch( morphTexture, ivec2( 0, gl_InstanceID ), 0 ).r;
	for ( int i = 0; i < MORPHTARGETS_COUNT; i ++ ) {
		morphTargetInfluences[i] =  texelFetch( morphTexture, ivec2( i + 1, gl_InstanceID ), 0 ).r;
	}
#endif`,MS=`#if defined( USE_MORPHCOLORS )
	vColor *= morphTargetBaseInfluence;
	for ( int i = 0; i < MORPHTARGETS_COUNT; i ++ ) {
		#if defined( USE_COLOR_ALPHA )
			if ( morphTargetInfluences[ i ] != 0.0 ) vColor += getMorph( gl_VertexID, i, 2 ) * morphTargetInfluences[ i ];
		#elif defined( USE_COLOR )
			if ( morphTargetInfluences[ i ] != 0.0 ) vColor += getMorph( gl_VertexID, i, 2 ).rgb * morphTargetInfluences[ i ];
		#endif
	}
#endif`,ES=`#ifdef USE_MORPHNORMALS
	objectNormal *= morphTargetBaseInfluence;
	for ( int i = 0; i < MORPHTARGETS_COUNT; i ++ ) {
		if ( morphTargetInfluences[ i ] != 0.0 ) objectNormal += getMorph( gl_VertexID, i, 1 ).xyz * morphTargetInfluences[ i ];
	}
#endif`,wS=`#ifdef USE_MORPHTARGETS
	#ifndef USE_INSTANCING_MORPH
		uniform float morphTargetBaseInfluence;
		uniform float morphTargetInfluences[ MORPHTARGETS_COUNT ];
	#endif
	uniform sampler2DArray morphTargetsTexture;
	uniform ivec2 morphTargetsTextureSize;
	vec4 getMorph( const in int vertexIndex, const in int morphTargetIndex, const in int offset ) {
		int texelIndex = vertexIndex * MORPHTARGETS_TEXTURE_STRIDE + offset;
		int y = texelIndex / morphTargetsTextureSize.x;
		int x = texelIndex - y * morphTargetsTextureSize.x;
		ivec3 morphUV = ivec3( x, y, morphTargetIndex );
		return texelFetch( morphTargetsTexture, morphUV, 0 );
	}
#endif`,TS=`#ifdef USE_MORPHTARGETS
	transformed *= morphTargetBaseInfluence;
	for ( int i = 0; i < MORPHTARGETS_COUNT; i ++ ) {
		if ( morphTargetInfluences[ i ] != 0.0 ) transformed += getMorph( gl_VertexID, i, 0 ).xyz * morphTargetInfluences[ i ];
	}
#endif`,AS=`float faceDirection = gl_FrontFacing ? 1.0 : - 1.0;
#ifdef FLAT_SHADED
	vec3 fdx = dFdx( vViewPosition );
	vec3 fdy = dFdy( vViewPosition );
	vec3 normal = normalize( cross( fdx, fdy ) );
#else
	vec3 normal = normalize( vNormal );
	#ifdef DOUBLE_SIDED
		normal *= faceDirection;
	#endif
#endif
#if defined( USE_NORMALMAP_TANGENTSPACE ) || defined( USE_CLEARCOAT_NORMALMAP ) || defined( USE_ANISOTROPY )
	#ifdef USE_TANGENT
		mat3 tbn = mat3( normalize( vTangent ), normalize( vBitangent ), normal );
	#else
		mat3 tbn = getTangentFrame( - vViewPosition, normal,
		#if defined( USE_NORMALMAP )
			vNormalMapUv
		#elif defined( USE_CLEARCOAT_NORMALMAP )
			vClearcoatNormalMapUv
		#else
			vUv
		#endif
		);
	#endif
	#if defined( DOUBLE_SIDED ) && ! defined( FLAT_SHADED )
		tbn[0] *= faceDirection;
		tbn[1] *= faceDirection;
	#endif
#endif
#ifdef USE_CLEARCOAT_NORMALMAP
	#ifdef USE_TANGENT
		mat3 tbn2 = mat3( normalize( vTangent ), normalize( vBitangent ), normal );
	#else
		mat3 tbn2 = getTangentFrame( - vViewPosition, normal, vClearcoatNormalMapUv );
	#endif
	#if defined( DOUBLE_SIDED ) && ! defined( FLAT_SHADED )
		tbn2[0] *= faceDirection;
		tbn2[1] *= faceDirection;
	#endif
#endif
vec3 nonPerturbedNormal = normal;`,RS=`#ifdef USE_NORMALMAP_OBJECTSPACE
	normal = texture2D( normalMap, vNormalMapUv ).xyz * 2.0 - 1.0;
	#ifdef FLIP_SIDED
		normal = - normal;
	#endif
	#ifdef DOUBLE_SIDED
		normal = normal * faceDirection;
	#endif
	normal = normalize( normalMatrix * normal );
#elif defined( USE_NORMALMAP_TANGENTSPACE )
	vec3 mapN = texture2D( normalMap, vNormalMapUv ).xyz * 2.0 - 1.0;
	mapN.xy *= normalScale;
	normal = normalize( tbn * mapN );
#elif defined( USE_BUMPMAP )
	normal = perturbNormalArb( - vViewPosition, normal, dHdxy_fwd(), faceDirection );
#endif`,CS=`#ifndef FLAT_SHADED
	varying vec3 vNormal;
	#ifdef USE_TANGENT
		varying vec3 vTangent;
		varying vec3 vBitangent;
	#endif
#endif`,PS=`#ifndef FLAT_SHADED
	varying vec3 vNormal;
	#ifdef USE_TANGENT
		varying vec3 vTangent;
		varying vec3 vBitangent;
	#endif
#endif`,IS=`#ifndef FLAT_SHADED
	vNormal = normalize( transformedNormal );
	#ifdef USE_TANGENT
		vTangent = normalize( transformedTangent );
		vBitangent = normalize( cross( vNormal, vTangent ) * tangent.w );
	#endif
#endif`,DS=`#ifdef USE_NORMALMAP
	uniform sampler2D normalMap;
	uniform vec2 normalScale;
#endif
#ifdef USE_NORMALMAP_OBJECTSPACE
	uniform mat3 normalMatrix;
#endif
#if ! defined ( USE_TANGENT ) && ( defined ( USE_NORMALMAP_TANGENTSPACE ) || defined ( USE_CLEARCOAT_NORMALMAP ) || defined( USE_ANISOTROPY ) )
	mat3 getTangentFrame( vec3 eye_pos, vec3 surf_norm, vec2 uv ) {
		vec3 q0 = dFdx( eye_pos.xyz );
		vec3 q1 = dFdy( eye_pos.xyz );
		vec2 st0 = dFdx( uv.st );
		vec2 st1 = dFdy( uv.st );
		vec3 N = surf_norm;
		vec3 q1perp = cross( q1, N );
		vec3 q0perp = cross( N, q0 );
		vec3 T = q1perp * st0.x + q0perp * st1.x;
		vec3 B = q1perp * st0.y + q0perp * st1.y;
		float det = max( dot( T, T ), dot( B, B ) );
		float scale = ( det == 0.0 ) ? 0.0 : inversesqrt( det );
		return mat3( T * scale, B * scale, N );
	}
#endif`,NS=`#ifdef USE_CLEARCOAT
	vec3 clearcoatNormal = nonPerturbedNormal;
#endif`,LS=`#ifdef USE_CLEARCOAT_NORMALMAP
	vec3 clearcoatMapN = texture2D( clearcoatNormalMap, vClearcoatNormalMapUv ).xyz * 2.0 - 1.0;
	clearcoatMapN.xy *= clearcoatNormalScale;
	clearcoatNormal = normalize( tbn2 * clearcoatMapN );
#endif`,US=`#ifdef USE_CLEARCOATMAP
	uniform sampler2D clearcoatMap;
#endif
#ifdef USE_CLEARCOAT_NORMALMAP
	uniform sampler2D clearcoatNormalMap;
	uniform vec2 clearcoatNormalScale;
#endif
#ifdef USE_CLEARCOAT_ROUGHNESSMAP
	uniform sampler2D clearcoatRoughnessMap;
#endif`,OS=`#ifdef USE_IRIDESCENCEMAP
	uniform sampler2D iridescenceMap;
#endif
#ifdef USE_IRIDESCENCE_THICKNESSMAP
	uniform sampler2D iridescenceThicknessMap;
#endif`,FS=`#ifdef OPAQUE
diffuseColor.a = 1.0;
#endif
#ifdef USE_TRANSMISSION
diffuseColor.a *= material.transmissionAlpha;
#endif
gl_FragColor = vec4( outgoingLight, diffuseColor.a );`,kS=`vec3 packNormalToRGB( const in vec3 normal ) {
	return normalize( normal ) * 0.5 + 0.5;
}
vec3 unpackRGBToNormal( const in vec3 rgb ) {
	return 2.0 * rgb.xyz - 1.0;
}
const float PackUpscale = 256. / 255.;const float UnpackDownscale = 255. / 256.;const float ShiftRight8 = 1. / 256.;
const float Inv255 = 1. / 255.;
const vec4 PackFactors = vec4( 1.0, 256.0, 256.0 * 256.0, 256.0 * 256.0 * 256.0 );
const vec2 UnpackFactors2 = vec2( UnpackDownscale, 1.0 / PackFactors.g );
const vec3 UnpackFactors3 = vec3( UnpackDownscale / PackFactors.rg, 1.0 / PackFactors.b );
const vec4 UnpackFactors4 = vec4( UnpackDownscale / PackFactors.rgb, 1.0 / PackFactors.a );
vec4 packDepthToRGBA( const in float v ) {
	if( v <= 0.0 )
		return vec4( 0., 0., 0., 0. );
	if( v >= 1.0 )
		return vec4( 1., 1., 1., 1. );
	float vuf;
	float af = modf( v * PackFactors.a, vuf );
	float bf = modf( vuf * ShiftRight8, vuf );
	float gf = modf( vuf * ShiftRight8, vuf );
	return vec4( vuf * Inv255, gf * PackUpscale, bf * PackUpscale, af );
}
vec3 packDepthToRGB( const in float v ) {
	if( v <= 0.0 )
		return vec3( 0., 0., 0. );
	if( v >= 1.0 )
		return vec3( 1., 1., 1. );
	float vuf;
	float bf = modf( v * PackFactors.b, vuf );
	float gf = modf( vuf * ShiftRight8, vuf );
	return vec3( vuf * Inv255, gf * PackUpscale, bf );
}
vec2 packDepthToRG( const in float v ) {
	if( v <= 0.0 )
		return vec2( 0., 0. );
	if( v >= 1.0 )
		return vec2( 1., 1. );
	float vuf;
	float gf = modf( v * 256., vuf );
	return vec2( vuf * Inv255, gf );
}
float unpackRGBAToDepth( const in vec4 v ) {
	return dot( v, UnpackFactors4 );
}
float unpackRGBToDepth( const in vec3 v ) {
	return dot( v, UnpackFactors3 );
}
float unpackRGToDepth( const in vec2 v ) {
	return v.r * UnpackFactors2.r + v.g * UnpackFactors2.g;
}
vec4 pack2HalfToRGBA( const in vec2 v ) {
	vec4 r = vec4( v.x, fract( v.x * 255.0 ), v.y, fract( v.y * 255.0 ) );
	return vec4( r.x - r.y / 255.0, r.y, r.z - r.w / 255.0, r.w );
}
vec2 unpackRGBATo2Half( const in vec4 v ) {
	return vec2( v.x + ( v.y / 255.0 ), v.z + ( v.w / 255.0 ) );
}
float viewZToOrthographicDepth( const in float viewZ, const in float near, const in float far ) {
	return ( viewZ + near ) / ( near - far );
}
float orthographicDepthToViewZ( const in float depth, const in float near, const in float far ) {
	return depth * ( near - far ) - near;
}
float viewZToPerspectiveDepth( const in float viewZ, const in float near, const in float far ) {
	return ( ( near + viewZ ) * far ) / ( ( far - near ) * viewZ );
}
float perspectiveDepthToViewZ( const in float depth, const in float near, const in float far ) {
	return ( near * far ) / ( ( far - near ) * depth - far );
}`,BS=`#ifdef PREMULTIPLIED_ALPHA
	gl_FragColor.rgb *= gl_FragColor.a;
#endif`,zS=`vec4 mvPosition = vec4( transformed, 1.0 );
#ifdef USE_BATCHING
	mvPosition = batchingMatrix * mvPosition;
#endif
#ifdef USE_INSTANCING
	mvPosition = instanceMatrix * mvPosition;
#endif
mvPosition = modelViewMatrix * mvPosition;
gl_Position = projectionMatrix * mvPosition;`,VS=`#ifdef DITHERING
	gl_FragColor.rgb = dithering( gl_FragColor.rgb );
#endif`,$S=`#ifdef DITHERING
	vec3 dithering( vec3 color ) {
		float grid_position = rand( gl_FragCoord.xy );
		vec3 dither_shift_RGB = vec3( 0.25 / 255.0, -0.25 / 255.0, 0.25 / 255.0 );
		dither_shift_RGB = mix( 2.0 * dither_shift_RGB, -2.0 * dither_shift_RGB, grid_position );
		return color + dither_shift_RGB;
	}
#endif`,HS=`float roughnessFactor = roughness;
#ifdef USE_ROUGHNESSMAP
	vec4 texelRoughness = texture2D( roughnessMap, vRoughnessMapUv );
	roughnessFactor *= texelRoughness.g;
#endif`,GS=`#ifdef USE_ROUGHNESSMAP
	uniform sampler2D roughnessMap;
#endif`,WS=`#if NUM_SPOT_LIGHT_COORDS > 0
	varying vec4 vSpotLightCoord[ NUM_SPOT_LIGHT_COORDS ];
#endif
#if NUM_SPOT_LIGHT_MAPS > 0
	uniform sampler2D spotLightMap[ NUM_SPOT_LIGHT_MAPS ];
#endif
#ifdef USE_SHADOWMAP
	#if NUM_DIR_LIGHT_SHADOWS > 0
		uniform sampler2D directionalShadowMap[ NUM_DIR_LIGHT_SHADOWS ];
		varying vec4 vDirectionalShadowCoord[ NUM_DIR_LIGHT_SHADOWS ];
		struct DirectionalLightShadow {
			float shadowIntensity;
			float shadowBias;
			float shadowNormalBias;
			float shadowRadius;
			vec2 shadowMapSize;
		};
		uniform DirectionalLightShadow directionalLightShadows[ NUM_DIR_LIGHT_SHADOWS ];
	#endif
	#if NUM_SPOT_LIGHT_SHADOWS > 0
		uniform sampler2D spotShadowMap[ NUM_SPOT_LIGHT_SHADOWS ];
		struct SpotLightShadow {
			float shadowIntensity;
			float shadowBias;
			float shadowNormalBias;
			float shadowRadius;
			vec2 shadowMapSize;
		};
		uniform SpotLightShadow spotLightShadows[ NUM_SPOT_LIGHT_SHADOWS ];
	#endif
	#if NUM_POINT_LIGHT_SHADOWS > 0
		uniform sampler2D pointShadowMap[ NUM_POINT_LIGHT_SHADOWS ];
		varying vec4 vPointShadowCoord[ NUM_POINT_LIGHT_SHADOWS ];
		struct PointLightShadow {
			float shadowIntensity;
			float shadowBias;
			float shadowNormalBias;
			float shadowRadius;
			vec2 shadowMapSize;
			float shadowCameraNear;
			float shadowCameraFar;
		};
		uniform PointLightShadow pointLightShadows[ NUM_POINT_LIGHT_SHADOWS ];
	#endif
	float texture2DCompare( sampler2D depths, vec2 uv, float compare ) {
		float depth = unpackRGBAToDepth( texture2D( depths, uv ) );
		#ifdef USE_REVERSED_DEPTH_BUFFER
			return step( depth, compare );
		#else
			return step( compare, depth );
		#endif
	}
	vec2 texture2DDistribution( sampler2D shadow, vec2 uv ) {
		return unpackRGBATo2Half( texture2D( shadow, uv ) );
	}
	float VSMShadow( sampler2D shadow, vec2 uv, float compare ) {
		float occlusion = 1.0;
		vec2 distribution = texture2DDistribution( shadow, uv );
		#ifdef USE_REVERSED_DEPTH_BUFFER
			float hard_shadow = step( distribution.x, compare );
		#else
			float hard_shadow = step( compare, distribution.x );
		#endif
		if ( hard_shadow != 1.0 ) {
			float distance = compare - distribution.x;
			float variance = max( 0.00000, distribution.y * distribution.y );
			float softness_probability = variance / (variance + distance * distance );			softness_probability = clamp( ( softness_probability - 0.3 ) / ( 0.95 - 0.3 ), 0.0, 1.0 );			occlusion = clamp( max( hard_shadow, softness_probability ), 0.0, 1.0 );
		}
		return occlusion;
	}
	float getShadow( sampler2D shadowMap, vec2 shadowMapSize, float shadowIntensity, float shadowBias, float shadowRadius, vec4 shadowCoord ) {
		float shadow = 1.0;
		shadowCoord.xyz /= shadowCoord.w;
		shadowCoord.z += shadowBias;
		bool inFrustum = shadowCoord.x >= 0.0 && shadowCoord.x <= 1.0 && shadowCoord.y >= 0.0 && shadowCoord.y <= 1.0;
		bool frustumTest = inFrustum && shadowCoord.z <= 1.0;
		if ( frustumTest ) {
		#if defined( SHADOWMAP_TYPE_PCF )
			vec2 texelSize = vec2( 1.0 ) / shadowMapSize;
			float dx0 = - texelSize.x * shadowRadius;
			float dy0 = - texelSize.y * shadowRadius;
			float dx1 = + texelSize.x * shadowRadius;
			float dy1 = + texelSize.y * shadowRadius;
			float dx2 = dx0 / 2.0;
			float dy2 = dy0 / 2.0;
			float dx3 = dx1 / 2.0;
			float dy3 = dy1 / 2.0;
			shadow = (
				texture2DCompare( shadowMap, shadowCoord.xy + vec2( dx0, dy0 ), shadowCoord.z ) +
				texture2DCompare( shadowMap, shadowCoord.xy + vec2( 0.0, dy0 ), shadowCoord.z ) +
				texture2DCompare( shadowMap, shadowCoord.xy + vec2( dx1, dy0 ), shadowCoord.z ) +
				texture2DCompare( shadowMap, shadowCoord.xy + vec2( dx2, dy2 ), shadowCoord.z ) +
				texture2DCompare( shadowMap, shadowCoord.xy + vec2( 0.0, dy2 ), shadowCoord.z ) +
				texture2DCompare( shadowMap, shadowCoord.xy + vec2( dx3, dy2 ), shadowCoord.z ) +
				texture2DCompare( shadowMap, shadowCoord.xy + vec2( dx0, 0.0 ), shadowCoord.z ) +
				texture2DCompare( shadowMap, shadowCoord.xy + vec2( dx2, 0.0 ), shadowCoord.z ) +
				texture2DCompare( shadowMap, shadowCoord.xy, shadowCoord.z ) +
				texture2DCompare( shadowMap, shadowCoord.xy + vec2( dx3, 0.0 ), shadowCoord.z ) +
				texture2DCompare( shadowMap, shadowCoord.xy + vec2( dx1, 0.0 ), shadowCoord.z ) +
				texture2DCompare( shadowMap, shadowCoord.xy + vec2( dx2, dy3 ), shadowCoord.z ) +
				texture2DCompare( shadowMap, shadowCoord.xy + vec2( 0.0, dy3 ), shadowCoord.z ) +
				texture2DCompare( shadowMap, shadowCoord.xy + vec2( dx3, dy3 ), shadowCoord.z ) +
				texture2DCompare( shadowMap, shadowCoord.xy + vec2( dx0, dy1 ), shadowCoord.z ) +
				texture2DCompare( shadowMap, shadowCoord.xy + vec2( 0.0, dy1 ), shadowCoord.z ) +
				texture2DCompare( shadowMap, shadowCoord.xy + vec2( dx1, dy1 ), shadowCoord.z )
			) * ( 1.0 / 17.0 );
		#elif defined( SHADOWMAP_TYPE_PCF_SOFT )
			vec2 texelSize = vec2( 1.0 ) / shadowMapSize;
			float dx = texelSize.x;
			float dy = texelSize.y;
			vec2 uv = shadowCoord.xy;
			vec2 f = fract( uv * shadowMapSize + 0.5 );
			uv -= f * texelSize;
			shadow = (
				texture2DCompare( shadowMap, uv, shadowCoord.z ) +
				texture2DCompare( shadowMap, uv + vec2( dx, 0.0 ), shadowCoord.z ) +
				texture2DCompare( shadowMap, uv + vec2( 0.0, dy ), shadowCoord.z ) +
				texture2DCompare( shadowMap, uv + texelSize, shadowCoord.z ) +
				mix( texture2DCompare( shadowMap, uv + vec2( -dx, 0.0 ), shadowCoord.z ),
					 texture2DCompare( shadowMap, uv + vec2( 2.0 * dx, 0.0 ), shadowCoord.z ),
					 f.x ) +
				mix( texture2DCompare( shadowMap, uv + vec2( -dx, dy ), shadowCoord.z ),
					 texture2DCompare( shadowMap, uv + vec2( 2.0 * dx, dy ), shadowCoord.z ),
					 f.x ) +
				mix( texture2DCompare( shadowMap, uv + vec2( 0.0, -dy ), shadowCoord.z ),
					 texture2DCompare( shadowMap, uv + vec2( 0.0, 2.0 * dy ), shadowCoord.z ),
					 f.y ) +
				mix( texture2DCompare( shadowMap, uv + vec2( dx, -dy ), shadowCoord.z ),
					 texture2DCompare( shadowMap, uv + vec2( dx, 2.0 * dy ), shadowCoord.z ),
					 f.y ) +
				mix( mix( texture2DCompare( shadowMap, uv + vec2( -dx, -dy ), shadowCoord.z ),
						  texture2DCompare( shadowMap, uv + vec2( 2.0 * dx, -dy ), shadowCoord.z ),
						  f.x ),
					 mix( texture2DCompare( shadowMap, uv + vec2( -dx, 2.0 * dy ), shadowCoord.z ),
						  texture2DCompare( shadowMap, uv + vec2( 2.0 * dx, 2.0 * dy ), shadowCoord.z ),
						  f.x ),
					 f.y )
			) * ( 1.0 / 9.0 );
		#elif defined( SHADOWMAP_TYPE_VSM )
			shadow = VSMShadow( shadowMap, shadowCoord.xy, shadowCoord.z );
		#else
			shadow = texture2DCompare( shadowMap, shadowCoord.xy, shadowCoord.z );
		#endif
		}
		return mix( 1.0, shadow, shadowIntensity );
	}
	vec2 cubeToUV( vec3 v, float texelSizeY ) {
		vec3 absV = abs( v );
		float scaleToCube = 1.0 / max( absV.x, max( absV.y, absV.z ) );
		absV *= scaleToCube;
		v *= scaleToCube * ( 1.0 - 2.0 * texelSizeY );
		vec2 planar = v.xy;
		float almostATexel = 1.5 * texelSizeY;
		float almostOne = 1.0 - almostATexel;
		if ( absV.z >= almostOne ) {
			if ( v.z > 0.0 )
				planar.x = 4.0 - v.x;
		} else if ( absV.x >= almostOne ) {
			float signX = sign( v.x );
			planar.x = v.z * signX + 2.0 * signX;
		} else if ( absV.y >= almostOne ) {
			float signY = sign( v.y );
			planar.x = v.x + 2.0 * signY + 2.0;
			planar.y = v.z * signY - 2.0;
		}
		return vec2( 0.125, 0.25 ) * planar + vec2( 0.375, 0.75 );
	}
	float getPointShadow( sampler2D shadowMap, vec2 shadowMapSize, float shadowIntensity, float shadowBias, float shadowRadius, vec4 shadowCoord, float shadowCameraNear, float shadowCameraFar ) {
		float shadow = 1.0;
		vec3 lightToPosition = shadowCoord.xyz;
		
		float lightToPositionLength = length( lightToPosition );
		if ( lightToPositionLength - shadowCameraFar <= 0.0 && lightToPositionLength - shadowCameraNear >= 0.0 ) {
			float dp = ( lightToPositionLength - shadowCameraNear ) / ( shadowCameraFar - shadowCameraNear );			dp += shadowBias;
			vec3 bd3D = normalize( lightToPosition );
			vec2 texelSize = vec2( 1.0 ) / ( shadowMapSize * vec2( 4.0, 2.0 ) );
			#if defined( SHADOWMAP_TYPE_PCF ) || defined( SHADOWMAP_TYPE_PCF_SOFT ) || defined( SHADOWMAP_TYPE_VSM )
				vec2 offset = vec2( - 1, 1 ) * shadowRadius * texelSize.y;
				shadow = (
					texture2DCompare( shadowMap, cubeToUV( bd3D + offset.xyy, texelSize.y ), dp ) +
					texture2DCompare( shadowMap, cubeToUV( bd3D + offset.yyy, texelSize.y ), dp ) +
					texture2DCompare( shadowMap, cubeToUV( bd3D + offset.xyx, texelSize.y ), dp ) +
					texture2DCompare( shadowMap, cubeToUV( bd3D + offset.yyx, texelSize.y ), dp ) +
					texture2DCompare( shadowMap, cubeToUV( bd3D, texelSize.y ), dp ) +
					texture2DCompare( shadowMap, cubeToUV( bd3D + offset.xxy, texelSize.y ), dp ) +
					texture2DCompare( shadowMap, cubeToUV( bd3D + offset.yxy, texelSize.y ), dp ) +
					texture2DCompare( shadowMap, cubeToUV( bd3D + offset.xxx, texelSize.y ), dp ) +
					texture2DCompare( shadowMap, cubeToUV( bd3D + offset.yxx, texelSize.y ), dp )
				) * ( 1.0 / 9.0 );
			#else
				shadow = texture2DCompare( shadowMap, cubeToUV( bd3D, texelSize.y ), dp );
			#endif
		}
		return mix( 1.0, shadow, shadowIntensity );
	}
#endif`,qS=`#if NUM_SPOT_LIGHT_COORDS > 0
	uniform mat4 spotLightMatrix[ NUM_SPOT_LIGHT_COORDS ];
	varying vec4 vSpotLightCoord[ NUM_SPOT_LIGHT_COORDS ];
#endif
#ifdef USE_SHADOWMAP
	#if NUM_DIR_LIGHT_SHADOWS > 0
		uniform mat4 directionalShadowMatrix[ NUM_DIR_LIGHT_SHADOWS ];
		varying vec4 vDirectionalShadowCoord[ NUM_DIR_LIGHT_SHADOWS ];
		struct DirectionalLightShadow {
			float shadowIntensity;
			float shadowBias;
			float shadowNormalBias;
			float shadowRadius;
			vec2 shadowMapSize;
		};
		uniform DirectionalLightShadow directionalLightShadows[ NUM_DIR_LIGHT_SHADOWS ];
	#endif
	#if NUM_SPOT_LIGHT_SHADOWS > 0
		struct SpotLightShadow {
			float shadowIntensity;
			float shadowBias;
			float shadowNormalBias;
			float shadowRadius;
			vec2 shadowMapSize;
		};
		uniform SpotLightShadow spotLightShadows[ NUM_SPOT_LIGHT_SHADOWS ];
	#endif
	#if NUM_POINT_LIGHT_SHADOWS > 0
		uniform mat4 pointShadowMatrix[ NUM_POINT_LIGHT_SHADOWS ];
		varying vec4 vPointShadowCoord[ NUM_POINT_LIGHT_SHADOWS ];
		struct PointLightShadow {
			float shadowIntensity;
			float shadowBias;
			float shadowNormalBias;
			float shadowRadius;
			vec2 shadowMapSize;
			float shadowCameraNear;
			float shadowCameraFar;
		};
		uniform PointLightShadow pointLightShadows[ NUM_POINT_LIGHT_SHADOWS ];
	#endif
#endif`,XS=`#if ( defined( USE_SHADOWMAP ) && ( NUM_DIR_LIGHT_SHADOWS > 0 || NUM_POINT_LIGHT_SHADOWS > 0 ) ) || ( NUM_SPOT_LIGHT_COORDS > 0 )
	vec3 shadowWorldNormal = inverseTransformDirection( transformedNormal, viewMatrix );
	vec4 shadowWorldPosition;
#endif
#if defined( USE_SHADOWMAP )
	#if NUM_DIR_LIGHT_SHADOWS > 0
		#pragma unroll_loop_start
		for ( int i = 0; i < NUM_DIR_LIGHT_SHADOWS; i ++ ) {
			shadowWorldPosition = worldPosition + vec4( shadowWorldNormal * directionalLightShadows[ i ].shadowNormalBias, 0 );
			vDirectionalShadowCoord[ i ] = directionalShadowMatrix[ i ] * shadowWorldPosition;
		}
		#pragma unroll_loop_end
	#endif
	#if NUM_POINT_LIGHT_SHADOWS > 0
		#pragma unroll_loop_start
		for ( int i = 0; i < NUM_POINT_LIGHT_SHADOWS; i ++ ) {
			shadowWorldPosition = worldPosition + vec4( shadowWorldNormal * pointLightShadows[ i ].shadowNormalBias, 0 );
			vPointShadowCoord[ i ] = pointShadowMatrix[ i ] * shadowWorldPosition;
		}
		#pragma unroll_loop_end
	#endif
#endif
#if NUM_SPOT_LIGHT_COORDS > 0
	#pragma unroll_loop_start
	for ( int i = 0; i < NUM_SPOT_LIGHT_COORDS; i ++ ) {
		shadowWorldPosition = worldPosition;
		#if ( defined( USE_SHADOWMAP ) && UNROLLED_LOOP_INDEX < NUM_SPOT_LIGHT_SHADOWS )
			shadowWorldPosition.xyz += shadowWorldNormal * spotLightShadows[ i ].shadowNormalBias;
		#endif
		vSpotLightCoord[ i ] = spotLightMatrix[ i ] * shadowWorldPosition;
	}
	#pragma unroll_loop_end
#endif`,jS=`float getShadowMask() {
	float shadow = 1.0;
	#ifdef USE_SHADOWMAP
	#if NUM_DIR_LIGHT_SHADOWS > 0
	DirectionalLightShadow directionalLight;
	#pragma unroll_loop_start
	for ( int i = 0; i < NUM_DIR_LIGHT_SHADOWS; i ++ ) {
		directionalLight = directionalLightShadows[ i ];
		shadow *= receiveShadow ? getShadow( directionalShadowMap[ i ], directionalLight.shadowMapSize, directionalLight.shadowIntensity, directionalLight.shadowBias, directionalLight.shadowRadius, vDirectionalShadowCoord[ i ] ) : 1.0;
	}
	#pragma unroll_loop_end
	#endif
	#if NUM_SPOT_LIGHT_SHADOWS > 0
	SpotLightShadow spotLight;
	#pragma unroll_loop_start
	for ( int i = 0; i < NUM_SPOT_LIGHT_SHADOWS; i ++ ) {
		spotLight = spotLightShadows[ i ];
		shadow *= receiveShadow ? getShadow( spotShadowMap[ i ], spotLight.shadowMapSize, spotLight.shadowIntensity, spotLight.shadowBias, spotLight.shadowRadius, vSpotLightCoord[ i ] ) : 1.0;
	}
	#pragma unroll_loop_end
	#endif
	#if NUM_POINT_LIGHT_SHADOWS > 0
	PointLightShadow pointLight;
	#pragma unroll_loop_start
	for ( int i = 0; i < NUM_POINT_LIGHT_SHADOWS; i ++ ) {
		pointLight = pointLightShadows[ i ];
		shadow *= receiveShadow ? getPointShadow( pointShadowMap[ i ], pointLight.shadowMapSize, pointLight.shadowIntensity, pointLight.shadowBias, pointLight.shadowRadius, vPointShadowCoord[ i ], pointLight.shadowCameraNear, pointLight.shadowCameraFar ) : 1.0;
	}
	#pragma unroll_loop_end
	#endif
	#endif
	return shadow;
}`,YS=`#ifdef USE_SKINNING
	mat4 boneMatX = getBoneMatrix( skinIndex.x );
	mat4 boneMatY = getBoneMatrix( skinIndex.y );
	mat4 boneMatZ = getBoneMatrix( skinIndex.z );
	mat4 boneMatW = getBoneMatrix( skinIndex.w );
#endif`,ZS=`#ifdef USE_SKINNING
	uniform mat4 bindMatrix;
	uniform mat4 bindMatrixInverse;
	uniform highp sampler2D boneTexture;
	mat4 getBoneMatrix( const in float i ) {
		int size = textureSize( boneTexture, 0 ).x;
		int j = int( i ) * 4;
		int x = j % size;
		int y = j / size;
		vec4 v1 = texelFetch( boneTexture, ivec2( x, y ), 0 );
		vec4 v2 = texelFetch( boneTexture, ivec2( x + 1, y ), 0 );
		vec4 v3 = texelFetch( boneTexture, ivec2( x + 2, y ), 0 );
		vec4 v4 = texelFetch( boneTexture, ivec2( x + 3, y ), 0 );
		return mat4( v1, v2, v3, v4 );
	}
#endif`,KS=`#ifdef USE_SKINNING
	vec4 skinVertex = bindMatrix * vec4( transformed, 1.0 );
	vec4 skinned = vec4( 0.0 );
	skinned += boneMatX * skinVertex * skinWeight.x;
	skinned += boneMatY * skinVertex * skinWeight.y;
	skinned += boneMatZ * skinVertex * skinWeight.z;
	skinned += boneMatW * skinVertex * skinWeight.w;
	transformed = ( bindMatrixInverse * skinned ).xyz;
#endif`,JS=`#ifdef USE_SKINNING
	mat4 skinMatrix = mat4( 0.0 );
	skinMatrix += skinWeight.x * boneMatX;
	skinMatrix += skinWeight.y * boneMatY;
	skinMatrix += skinWeight.z * boneMatZ;
	skinMatrix += skinWeight.w * boneMatW;
	skinMatrix = bindMatrixInverse * skinMatrix * bindMatrix;
	objectNormal = vec4( skinMatrix * vec4( objectNormal, 0.0 ) ).xyz;
	#ifdef USE_TANGENT
		objectTangent = vec4( skinMatrix * vec4( objectTangent, 0.0 ) ).xyz;
	#endif
#endif`,QS=`float specularStrength;
#ifdef USE_SPECULARMAP
	vec4 texelSpecular = texture2D( specularMap, vSpecularMapUv );
	specularStrength = texelSpecular.r;
#else
	specularStrength = 1.0;
#endif`,eM=`#ifdef USE_SPECULARMAP
	uniform sampler2D specularMap;
#endif`,tM=`#if defined( TONE_MAPPING )
	gl_FragColor.rgb = toneMapping( gl_FragColor.rgb );
#endif`,nM=`#ifndef saturate
#define saturate( a ) clamp( a, 0.0, 1.0 )
#endif
uniform float toneMappingExposure;
vec3 LinearToneMapping( vec3 color ) {
	return saturate( toneMappingExposure * color );
}
vec3 ReinhardToneMapping( vec3 color ) {
	color *= toneMappingExposure;
	return saturate( color / ( vec3( 1.0 ) + color ) );
}
vec3 CineonToneMapping( vec3 color ) {
	color *= toneMappingExposure;
	color = max( vec3( 0.0 ), color - 0.004 );
	return pow( ( color * ( 6.2 * color + 0.5 ) ) / ( color * ( 6.2 * color + 1.7 ) + 0.06 ), vec3( 2.2 ) );
}
vec3 RRTAndODTFit( vec3 v ) {
	vec3 a = v * ( v + 0.0245786 ) - 0.000090537;
	vec3 b = v * ( 0.983729 * v + 0.4329510 ) + 0.238081;
	return a / b;
}
vec3 ACESFilmicToneMapping( vec3 color ) {
	const mat3 ACESInputMat = mat3(
		vec3( 0.59719, 0.07600, 0.02840 ),		vec3( 0.35458, 0.90834, 0.13383 ),
		vec3( 0.04823, 0.01566, 0.83777 )
	);
	const mat3 ACESOutputMat = mat3(
		vec3(  1.60475, -0.10208, -0.00327 ),		vec3( -0.53108,  1.10813, -0.07276 ),
		vec3( -0.07367, -0.00605,  1.07602 )
	);
	color *= toneMappingExposure / 0.6;
	color = ACESInputMat * color;
	color = RRTAndODTFit( color );
	color = ACESOutputMat * color;
	return saturate( color );
}
const mat3 LINEAR_REC2020_TO_LINEAR_SRGB = mat3(
	vec3( 1.6605, - 0.1246, - 0.0182 ),
	vec3( - 0.5876, 1.1329, - 0.1006 ),
	vec3( - 0.0728, - 0.0083, 1.1187 )
);
const mat3 LINEAR_SRGB_TO_LINEAR_REC2020 = mat3(
	vec3( 0.6274, 0.0691, 0.0164 ),
	vec3( 0.3293, 0.9195, 0.0880 ),
	vec3( 0.0433, 0.0113, 0.8956 )
);
vec3 agxDefaultContrastApprox( vec3 x ) {
	vec3 x2 = x * x;
	vec3 x4 = x2 * x2;
	return + 15.5 * x4 * x2
		- 40.14 * x4 * x
		+ 31.96 * x4
		- 6.868 * x2 * x
		+ 0.4298 * x2
		+ 0.1191 * x
		- 0.00232;
}
vec3 AgXToneMapping( vec3 color ) {
	const mat3 AgXInsetMatrix = mat3(
		vec3( 0.856627153315983, 0.137318972929847, 0.11189821299995 ),
		vec3( 0.0951212405381588, 0.761241990602591, 0.0767994186031903 ),
		vec3( 0.0482516061458583, 0.101439036467562, 0.811302368396859 )
	);
	const mat3 AgXOutsetMatrix = mat3(
		vec3( 1.1271005818144368, - 0.1413297634984383, - 0.14132976349843826 ),
		vec3( - 0.11060664309660323, 1.157823702216272, - 0.11060664309660294 ),
		vec3( - 0.016493938717834573, - 0.016493938717834257, 1.2519364065950405 )
	);
	const float AgxMinEv = - 12.47393;	const float AgxMaxEv = 4.026069;
	color *= toneMappingExposure;
	color = LINEAR_SRGB_TO_LINEAR_REC2020 * color;
	color = AgXInsetMatrix * color;
	color = max( color, 1e-10 );	color = log2( color );
	color = ( color - AgxMinEv ) / ( AgxMaxEv - AgxMinEv );
	color = clamp( color, 0.0, 1.0 );
	color = agxDefaultContrastApprox( color );
	color = AgXOutsetMatrix * color;
	color = pow( max( vec3( 0.0 ), color ), vec3( 2.2 ) );
	color = LINEAR_REC2020_TO_LINEAR_SRGB * color;
	color = clamp( color, 0.0, 1.0 );
	return color;
}
vec3 NeutralToneMapping( vec3 color ) {
	const float StartCompression = 0.8 - 0.04;
	const float Desaturation = 0.15;
	color *= toneMappingExposure;
	float x = min( color.r, min( color.g, color.b ) );
	float offset = x < 0.08 ? x - 6.25 * x * x : 0.04;
	color -= offset;
	float peak = max( color.r, max( color.g, color.b ) );
	if ( peak < StartCompression ) return color;
	float d = 1. - StartCompression;
	float newPeak = 1. - d * d / ( peak + d - StartCompression );
	color *= newPeak / peak;
	float g = 1. - 1. / ( Desaturation * ( peak - newPeak ) + 1. );
	return mix( color, vec3( newPeak ), g );
}
vec3 CustomToneMapping( vec3 color ) { return color; }`,iM=`#ifdef USE_TRANSMISSION
	material.transmission = transmission;
	material.transmissionAlpha = 1.0;
	material.thickness = thickness;
	material.attenuationDistance = attenuationDistance;
	material.attenuationColor = attenuationColor;
	#ifdef USE_TRANSMISSIONMAP
		material.transmission *= texture2D( transmissionMap, vTransmissionMapUv ).r;
	#endif
	#ifdef USE_THICKNESSMAP
		material.thickness *= texture2D( thicknessMap, vThicknessMapUv ).g;
	#endif
	vec3 pos = vWorldPosition;
	vec3 v = normalize( cameraPosition - pos );
	vec3 n = inverseTransformDirection( normal, viewMatrix );
	vec4 transmitted = getIBLVolumeRefraction(
		n, v, material.roughness, material.diffuseColor, material.specularColor, material.specularF90,
		pos, modelMatrix, viewMatrix, projectionMatrix, material.dispersion, material.ior, material.thickness,
		material.attenuationColor, material.attenuationDistance );
	material.transmissionAlpha = mix( material.transmissionAlpha, transmitted.a, material.transmission );
	totalDiffuse = mix( totalDiffuse, transmitted.rgb, material.transmission );
#endif`,rM=`#ifdef USE_TRANSMISSION
	uniform float transmission;
	uniform float thickness;
	uniform float attenuationDistance;
	uniform vec3 attenuationColor;
	#ifdef USE_TRANSMISSIONMAP
		uniform sampler2D transmissionMap;
	#endif
	#ifdef USE_THICKNESSMAP
		uniform sampler2D thicknessMap;
	#endif
	uniform vec2 transmissionSamplerSize;
	uniform sampler2D transmissionSamplerMap;
	uniform mat4 modelMatrix;
	uniform mat4 projectionMatrix;
	varying vec3 vWorldPosition;
	float w0( float a ) {
		return ( 1.0 / 6.0 ) * ( a * ( a * ( - a + 3.0 ) - 3.0 ) + 1.0 );
	}
	float w1( float a ) {
		return ( 1.0 / 6.0 ) * ( a *  a * ( 3.0 * a - 6.0 ) + 4.0 );
	}
	float w2( float a ){
		return ( 1.0 / 6.0 ) * ( a * ( a * ( - 3.0 * a + 3.0 ) + 3.0 ) + 1.0 );
	}
	float w3( float a ) {
		return ( 1.0 / 6.0 ) * ( a * a * a );
	}
	float g0( float a ) {
		return w0( a ) + w1( a );
	}
	float g1( float a ) {
		return w2( a ) + w3( a );
	}
	float h0( float a ) {
		return - 1.0 + w1( a ) / ( w0( a ) + w1( a ) );
	}
	float h1( float a ) {
		return 1.0 + w3( a ) / ( w2( a ) + w3( a ) );
	}
	vec4 bicubic( sampler2D tex, vec2 uv, vec4 texelSize, float lod ) {
		uv = uv * texelSize.zw + 0.5;
		vec2 iuv = floor( uv );
		vec2 fuv = fract( uv );
		float g0x = g0( fuv.x );
		float g1x = g1( fuv.x );
		float h0x = h0( fuv.x );
		float h1x = h1( fuv.x );
		float h0y = h0( fuv.y );
		float h1y = h1( fuv.y );
		vec2 p0 = ( vec2( iuv.x + h0x, iuv.y + h0y ) - 0.5 ) * texelSize.xy;
		vec2 p1 = ( vec2( iuv.x + h1x, iuv.y + h0y ) - 0.5 ) * texelSize.xy;
		vec2 p2 = ( vec2( iuv.x + h0x, iuv.y + h1y ) - 0.5 ) * texelSize.xy;
		vec2 p3 = ( vec2( iuv.x + h1x, iuv.y + h1y ) - 0.5 ) * texelSize.xy;
		return g0( fuv.y ) * ( g0x * textureLod( tex, p0, lod ) + g1x * textureLod( tex, p1, lod ) ) +
			g1( fuv.y ) * ( g0x * textureLod( tex, p2, lod ) + g1x * textureLod( tex, p3, lod ) );
	}
	vec4 textureBicubic( sampler2D sampler, vec2 uv, float lod ) {
		vec2 fLodSize = vec2( textureSize( sampler, int( lod ) ) );
		vec2 cLodSize = vec2( textureSize( sampler, int( lod + 1.0 ) ) );
		vec2 fLodSizeInv = 1.0 / fLodSize;
		vec2 cLodSizeInv = 1.0 / cLodSize;
		vec4 fSample = bicubic( sampler, uv, vec4( fLodSizeInv, fLodSize ), floor( lod ) );
		vec4 cSample = bicubic( sampler, uv, vec4( cLodSizeInv, cLodSize ), ceil( lod ) );
		return mix( fSample, cSample, fract( lod ) );
	}
	vec3 getVolumeTransmissionRay( const in vec3 n, const in vec3 v, const in float thickness, const in float ior, const in mat4 modelMatrix ) {
		vec3 refractionVector = refract( - v, normalize( n ), 1.0 / ior );
		vec3 modelScale;
		modelScale.x = length( vec3( modelMatrix[ 0 ].xyz ) );
		modelScale.y = length( vec3( modelMatrix[ 1 ].xyz ) );
		modelScale.z = length( vec3( modelMatrix[ 2 ].xyz ) );
		return normalize( refractionVector ) * thickness * modelScale;
	}
	float applyIorToRoughness( const in float roughness, const in float ior ) {
		return roughness * clamp( ior * 2.0 - 2.0, 0.0, 1.0 );
	}
	vec4 getTransmissionSample( const in vec2 fragCoord, const in float roughness, const in float ior ) {
		float lod = log2( transmissionSamplerSize.x ) * applyIorToRoughness( roughness, ior );
		return textureBicubic( transmissionSamplerMap, fragCoord.xy, lod );
	}
	vec3 volumeAttenuation( const in float transmissionDistance, const in vec3 attenuationColor, const in float attenuationDistance ) {
		if ( isinf( attenuationDistance ) ) {
			return vec3( 1.0 );
		} else {
			vec3 attenuationCoefficient = -log( attenuationColor ) / attenuationDistance;
			vec3 transmittance = exp( - attenuationCoefficient * transmissionDistance );			return transmittance;
		}
	}
	vec4 getIBLVolumeRefraction( const in vec3 n, const in vec3 v, const in float roughness, const in vec3 diffuseColor,
		const in vec3 specularColor, const in float specularF90, const in vec3 position, const in mat4 modelMatrix,
		const in mat4 viewMatrix, const in mat4 projMatrix, const in float dispersion, const in float ior, const in float thickness,
		const in vec3 attenuationColor, const in float attenuationDistance ) {
		vec4 transmittedLight;
		vec3 transmittance;
		#ifdef USE_DISPERSION
			float halfSpread = ( ior - 1.0 ) * 0.025 * dispersion;
			vec3 iors = vec3( ior - halfSpread, ior, ior + halfSpread );
			for ( int i = 0; i < 3; i ++ ) {
				vec3 transmissionRay = getVolumeTransmissionRay( n, v, thickness, iors[ i ], modelMatrix );
				vec3 refractedRayExit = position + transmissionRay;
				vec4 ndcPos = projMatrix * viewMatrix * vec4( refractedRayExit, 1.0 );
				vec2 refractionCoords = ndcPos.xy / ndcPos.w;
				refractionCoords += 1.0;
				refractionCoords /= 2.0;
				vec4 transmissionSample = getTransmissionSample( refractionCoords, roughness, iors[ i ] );
				transmittedLight[ i ] = transmissionSample[ i ];
				transmittedLight.a += transmissionSample.a;
				transmittance[ i ] = diffuseColor[ i ] * volumeAttenuation( length( transmissionRay ), attenuationColor, attenuationDistance )[ i ];
			}
			transmittedLight.a /= 3.0;
		#else
			vec3 transmissionRay = getVolumeTransmissionRay( n, v, thickness, ior, modelMatrix );
			vec3 refractedRayExit = position + transmissionRay;
			vec4 ndcPos = projMatrix * viewMatrix * vec4( refractedRayExit, 1.0 );
			vec2 refractionCoords = ndcPos.xy / ndcPos.w;
			refractionCoords += 1.0;
			refractionCoords /= 2.0;
			transmittedLight = getTransmissionSample( refractionCoords, roughness, ior );
			transmittance = diffuseColor * volumeAttenuation( length( transmissionRay ), attenuationColor, attenuationDistance );
		#endif
		vec3 attenuatedColor = transmittance * transmittedLight.rgb;
		vec3 F = EnvironmentBRDF( n, v, specularColor, specularF90, roughness );
		float transmittanceFactor = ( transmittance.r + transmittance.g + transmittance.b ) / 3.0;
		return vec4( ( 1.0 - F ) * attenuatedColor, 1.0 - ( 1.0 - transmittedLight.a ) * transmittanceFactor );
	}
#endif`,sM=`#if defined( USE_UV ) || defined( USE_ANISOTROPY )
	varying vec2 vUv;
#endif
#ifdef USE_MAP
	varying vec2 vMapUv;
#endif
#ifdef USE_ALPHAMAP
	varying vec2 vAlphaMapUv;
#endif
#ifdef USE_LIGHTMAP
	varying vec2 vLightMapUv;
#endif
#ifdef USE_AOMAP
	varying vec2 vAoMapUv;
#endif
#ifdef USE_BUMPMAP
	varying vec2 vBumpMapUv;
#endif
#ifdef USE_NORMALMAP
	varying vec2 vNormalMapUv;
#endif
#ifdef USE_EMISSIVEMAP
	varying vec2 vEmissiveMapUv;
#endif
#ifdef USE_METALNESSMAP
	varying vec2 vMetalnessMapUv;
#endif
#ifdef USE_ROUGHNESSMAP
	varying vec2 vRoughnessMapUv;
#endif
#ifdef USE_ANISOTROPYMAP
	varying vec2 vAnisotropyMapUv;
#endif
#ifdef USE_CLEARCOATMAP
	varying vec2 vClearcoatMapUv;
#endif
#ifdef USE_CLEARCOAT_NORMALMAP
	varying vec2 vClearcoatNormalMapUv;
#endif
#ifdef USE_CLEARCOAT_ROUGHNESSMAP
	varying vec2 vClearcoatRoughnessMapUv;
#endif
#ifdef USE_IRIDESCENCEMAP
	varying vec2 vIridescenceMapUv;
#endif
#ifdef USE_IRIDESCENCE_THICKNESSMAP
	varying vec2 vIridescenceThicknessMapUv;
#endif
#ifdef USE_SHEEN_COLORMAP
	varying vec2 vSheenColorMapUv;
#endif
#ifdef USE_SHEEN_ROUGHNESSMAP
	varying vec2 vSheenRoughnessMapUv;
#endif
#ifdef USE_SPECULARMAP
	varying vec2 vSpecularMapUv;
#endif
#ifdef USE_SPECULAR_COLORMAP
	varying vec2 vSpecularColorMapUv;
#endif
#ifdef USE_SPECULAR_INTENSITYMAP
	varying vec2 vSpecularIntensityMapUv;
#endif
#ifdef USE_TRANSMISSIONMAP
	uniform mat3 transmissionMapTransform;
	varying vec2 vTransmissionMapUv;
#endif
#ifdef USE_THICKNESSMAP
	uniform mat3 thicknessMapTransform;
	varying vec2 vThicknessMapUv;
#endif`,oM=`#if defined( USE_UV ) || defined( USE_ANISOTROPY )
	varying vec2 vUv;
#endif
#ifdef USE_MAP
	uniform mat3 mapTransform;
	varying vec2 vMapUv;
#endif
#ifdef USE_ALPHAMAP
	uniform mat3 alphaMapTransform;
	varying vec2 vAlphaMapUv;
#endif
#ifdef USE_LIGHTMAP
	uniform mat3 lightMapTransform;
	varying vec2 vLightMapUv;
#endif
#ifdef USE_AOMAP
	uniform mat3 aoMapTransform;
	varying vec2 vAoMapUv;
#endif
#ifdef USE_BUMPMAP
	uniform mat3 bumpMapTransform;
	varying vec2 vBumpMapUv;
#endif
#ifdef USE_NORMALMAP
	uniform mat3 normalMapTransform;
	varying vec2 vNormalMapUv;
#endif
#ifdef USE_DISPLACEMENTMAP
	uniform mat3 displacementMapTransform;
	varying vec2 vDisplacementMapUv;
#endif
#ifdef USE_EMISSIVEMAP
	uniform mat3 emissiveMapTransform;
	varying vec2 vEmissiveMapUv;
#endif
#ifdef USE_METALNESSMAP
	uniform mat3 metalnessMapTransform;
	varying vec2 vMetalnessMapUv;
#endif
#ifdef USE_ROUGHNESSMAP
	uniform mat3 roughnessMapTransform;
	varying vec2 vRoughnessMapUv;
#endif
#ifdef USE_ANISOTROPYMAP
	uniform mat3 anisotropyMapTransform;
	varying vec2 vAnisotropyMapUv;
#endif
#ifdef USE_CLEARCOATMAP
	uniform mat3 clearcoatMapTransform;
	varying vec2 vClearcoatMapUv;
#endif
#ifdef USE_CLEARCOAT_NORMALMAP
	uniform mat3 clearcoatNormalMapTransform;
	varying vec2 vClearcoatNormalMapUv;
#endif
#ifdef USE_CLEARCOAT_ROUGHNESSMAP
	uniform mat3 clearcoatRoughnessMapTransform;
	varying vec2 vClearcoatRoughnessMapUv;
#endif
#ifdef USE_SHEEN_COLORMAP
	uniform mat3 sheenColorMapTransform;
	varying vec2 vSheenColorMapUv;
#endif
#ifdef USE_SHEEN_ROUGHNESSMAP
	uniform mat3 sheenRoughnessMapTransform;
	varying vec2 vSheenRoughnessMapUv;
#endif
#ifdef USE_IRIDESCENCEMAP
	uniform mat3 iridescenceMapTransform;
	varying vec2 vIridescenceMapUv;
#endif
#ifdef USE_IRIDESCENCE_THICKNESSMAP
	uniform mat3 iridescenceThicknessMapTransform;
	varying vec2 vIridescenceThicknessMapUv;
#endif
#ifdef USE_SPECULARMAP
	uniform mat3 specularMapTransform;
	varying vec2 vSpecularMapUv;
#endif
#ifdef USE_SPECULAR_COLORMAP
	uniform mat3 specularColorMapTransform;
	varying vec2 vSpecularColorMapUv;
#endif
#ifdef USE_SPECULAR_INTENSITYMAP
	uniform mat3 specularIntensityMapTransform;
	varying vec2 vSpecularIntensityMapUv;
#endif
#ifdef USE_TRANSMISSIONMAP
	uniform mat3 transmissionMapTransform;
	varying vec2 vTransmissionMapUv;
#endif
#ifdef USE_THICKNESSMAP
	uniform mat3 thicknessMapTransform;
	varying vec2 vThicknessMapUv;
#endif`,aM=`#if defined( USE_UV ) || defined( USE_ANISOTROPY )
	vUv = vec3( uv, 1 ).xy;
#endif
#ifdef USE_MAP
	vMapUv = ( mapTransform * vec3( MAP_UV, 1 ) ).xy;
#endif
#ifdef USE_ALPHAMAP
	vAlphaMapUv = ( alphaMapTransform * vec3( ALPHAMAP_UV, 1 ) ).xy;
#endif
#ifdef USE_LIGHTMAP
	vLightMapUv = ( lightMapTransform * vec3( LIGHTMAP_UV, 1 ) ).xy;
#endif
#ifdef USE_AOMAP
	vAoMapUv = ( aoMapTransform * vec3( AOMAP_UV, 1 ) ).xy;
#endif
#ifdef USE_BUMPMAP
	vBumpMapUv = ( bumpMapTransform * vec3( BUMPMAP_UV, 1 ) ).xy;
#endif
#ifdef USE_NORMALMAP
	vNormalMapUv = ( normalMapTransform * vec3( NORMALMAP_UV, 1 ) ).xy;
#endif
#ifdef USE_DISPLACEMENTMAP
	vDisplacementMapUv = ( displacementMapTransform * vec3( DISPLACEMENTMAP_UV, 1 ) ).xy;
#endif
#ifdef USE_EMISSIVEMAP
	vEmissiveMapUv = ( emissiveMapTransform * vec3( EMISSIVEMAP_UV, 1 ) ).xy;
#endif
#ifdef USE_METALNESSMAP
	vMetalnessMapUv = ( metalnessMapTransform * vec3( METALNESSMAP_UV, 1 ) ).xy;
#endif
#ifdef USE_ROUGHNESSMAP
	vRoughnessMapUv = ( roughnessMapTransform * vec3( ROUGHNESSMAP_UV, 1 ) ).xy;
#endif
#ifdef USE_ANISOTROPYMAP
	vAnisotropyMapUv = ( anisotropyMapTransform * vec3( ANISOTROPYMAP_UV, 1 ) ).xy;
#endif
#ifdef USE_CLEARCOATMAP
	vClearcoatMapUv = ( clearcoatMapTransform * vec3( CLEARCOATMAP_UV, 1 ) ).xy;
#endif
#ifdef USE_CLEARCOAT_NORMALMAP
	vClearcoatNormalMapUv = ( clearcoatNormalMapTransform * vec3( CLEARCOAT_NORMALMAP_UV, 1 ) ).xy;
#endif
#ifdef USE_CLEARCOAT_ROUGHNESSMAP
	vClearcoatRoughnessMapUv = ( clearcoatRoughnessMapTransform * vec3( CLEARCOAT_ROUGHNESSMAP_UV, 1 ) ).xy;
#endif
#ifdef USE_IRIDESCENCEMAP
	vIridescenceMapUv = ( iridescenceMapTransform * vec3( IRIDESCENCEMAP_UV, 1 ) ).xy;
#endif
#ifdef USE_IRIDESCENCE_THICKNESSMAP
	vIridescenceThicknessMapUv = ( iridescenceThicknessMapTransform * vec3( IRIDESCENCE_THICKNESSMAP_UV, 1 ) ).xy;
#endif
#ifdef USE_SHEEN_COLORMAP
	vSheenColorMapUv = ( sheenColorMapTransform * vec3( SHEEN_COLORMAP_UV, 1 ) ).xy;
#endif
#ifdef USE_SHEEN_ROUGHNESSMAP
	vSheenRoughnessMapUv = ( sheenRoughnessMapTransform * vec3( SHEEN_ROUGHNESSMAP_UV, 1 ) ).xy;
#endif
#ifdef USE_SPECULARMAP
	vSpecularMapUv = ( specularMapTransform * vec3( SPECULARMAP_UV, 1 ) ).xy;
#endif
#ifdef USE_SPECULAR_COLORMAP
	vSpecularColorMapUv = ( specularColorMapTransform * vec3( SPECULAR_COLORMAP_UV, 1 ) ).xy;
#endif
#ifdef USE_SPECULAR_INTENSITYMAP
	vSpecularIntensityMapUv = ( specularIntensityMapTransform * vec3( SPECULAR_INTENSITYMAP_UV, 1 ) ).xy;
#endif
#ifdef USE_TRANSMISSIONMAP
	vTransmissionMapUv = ( transmissionMapTransform * vec3( TRANSMISSIONMAP_UV, 1 ) ).xy;
#endif
#ifdef USE_THICKNESSMAP
	vThicknessMapUv = ( thicknessMapTransform * vec3( THICKNESSMAP_UV, 1 ) ).xy;
#endif`,cM=`#if defined( USE_ENVMAP ) || defined( DISTANCE ) || defined ( USE_SHADOWMAP ) || defined ( USE_TRANSMISSION ) || NUM_SPOT_LIGHT_COORDS > 0
	vec4 worldPosition = vec4( transformed, 1.0 );
	#ifdef USE_BATCHING
		worldPosition = batchingMatrix * worldPosition;
	#endif
	#ifdef USE_INSTANCING
		worldPosition = instanceMatrix * worldPosition;
	#endif
	worldPosition = modelMatrix * worldPosition;
#endif`,lM=`varying vec2 vUv;
uniform mat3 uvTransform;
void main() {
	vUv = ( uvTransform * vec3( uv, 1 ) ).xy;
	gl_Position = vec4( position.xy, 1.0, 1.0 );
}`,uM=`uniform sampler2D t2D;
uniform float backgroundIntensity;
varying vec2 vUv;
void main() {
	vec4 texColor = texture2D( t2D, vUv );
	#ifdef DECODE_VIDEO_TEXTURE
		texColor = vec4( mix( pow( texColor.rgb * 0.9478672986 + vec3( 0.0521327014 ), vec3( 2.4 ) ), texColor.rgb * 0.0773993808, vec3( lessThanEqual( texColor.rgb, vec3( 0.04045 ) ) ) ), texColor.w );
	#endif
	texColor.rgb *= backgroundIntensity;
	gl_FragColor = texColor;
	#include <tonemapping_fragment>
	#include <colorspace_fragment>
}`,hM=`varying vec3 vWorldDirection;
#include <common>
void main() {
	vWorldDirection = transformDirection( position, modelMatrix );
	#include <begin_vertex>
	#include <project_vertex>
	gl_Position.z = gl_Position.w;
}`,dM=`#ifdef ENVMAP_TYPE_CUBE
	uniform samplerCube envMap;
#elif defined( ENVMAP_TYPE_CUBE_UV )
	uniform sampler2D envMap;
#endif
uniform float flipEnvMap;
uniform float backgroundBlurriness;
uniform float backgroundIntensity;
uniform mat3 backgroundRotation;
varying vec3 vWorldDirection;
#include <cube_uv_reflection_fragment>
void main() {
	#ifdef ENVMAP_TYPE_CUBE
		vec4 texColor = textureCube( envMap, backgroundRotation * vec3( flipEnvMap * vWorldDirection.x, vWorldDirection.yz ) );
	#elif defined( ENVMAP_TYPE_CUBE_UV )
		vec4 texColor = textureCubeUV( envMap, backgroundRotation * vWorldDirection, backgroundBlurriness );
	#else
		vec4 texColor = vec4( 0.0, 0.0, 0.0, 1.0 );
	#endif
	texColor.rgb *= backgroundIntensity;
	gl_FragColor = texColor;
	#include <tonemapping_fragment>
	#include <colorspace_fragment>
}`,fM=`varying vec3 vWorldDirection;
#include <common>
void main() {
	vWorldDirection = transformDirection( position, modelMatrix );
	#include <begin_vertex>
	#include <project_vertex>
	gl_Position.z = gl_Position.w;
}`,pM=`uniform samplerCube tCube;
uniform float tFlip;
uniform float opacity;
varying vec3 vWorldDirection;
void main() {
	vec4 texColor = textureCube( tCube, vec3( tFlip * vWorldDirection.x, vWorldDirection.yz ) );
	gl_FragColor = texColor;
	gl_FragColor.a *= opacity;
	#include <tonemapping_fragment>
	#include <colorspace_fragment>
}`,mM=`#include <common>
#include <batching_pars_vertex>
#include <uv_pars_vertex>
#include <displacementmap_pars_vertex>
#include <morphtarget_pars_vertex>
#include <skinning_pars_vertex>
#include <logdepthbuf_pars_vertex>
#include <clipping_planes_pars_vertex>
varying vec2 vHighPrecisionZW;
void main() {
	#include <uv_vertex>
	#include <batching_vertex>
	#include <skinbase_vertex>
	#include <morphinstance_vertex>
	#ifdef USE_DISPLACEMENTMAP
		#include <beginnormal_vertex>
		#include <morphnormal_vertex>
		#include <skinnormal_vertex>
	#endif
	#include <begin_vertex>
	#include <morphtarget_vertex>
	#include <skinning_vertex>
	#include <displacementmap_vertex>
	#include <project_vertex>
	#include <logdepthbuf_vertex>
	#include <clipping_planes_vertex>
	vHighPrecisionZW = gl_Position.zw;
}`,gM=`#if DEPTH_PACKING == 3200
	uniform float opacity;
#endif
#include <common>
#include <packing>
#include <uv_pars_fragment>
#include <map_pars_fragment>
#include <alphamap_pars_fragment>
#include <alphatest_pars_fragment>
#include <alphahash_pars_fragment>
#include <logdepthbuf_pars_fragment>
#include <clipping_planes_pars_fragment>
varying vec2 vHighPrecisionZW;
void main() {
	vec4 diffuseColor = vec4( 1.0 );
	#include <clipping_planes_fragment>
	#if DEPTH_PACKING == 3200
		diffuseColor.a = opacity;
	#endif
	#include <map_fragment>
	#include <alphamap_fragment>
	#include <alphatest_fragment>
	#include <alphahash_fragment>
	#include <logdepthbuf_fragment>
	#ifdef USE_REVERSED_DEPTH_BUFFER
		float fragCoordZ = vHighPrecisionZW[ 0 ] / vHighPrecisionZW[ 1 ];
	#else
		float fragCoordZ = 0.5 * vHighPrecisionZW[ 0 ] / vHighPrecisionZW[ 1 ] + 0.5;
	#endif
	#if DEPTH_PACKING == 3200
		gl_FragColor = vec4( vec3( 1.0 - fragCoordZ ), opacity );
	#elif DEPTH_PACKING == 3201
		gl_FragColor = packDepthToRGBA( fragCoordZ );
	#elif DEPTH_PACKING == 3202
		gl_FragColor = vec4( packDepthToRGB( fragCoordZ ), 1.0 );
	#elif DEPTH_PACKING == 3203
		gl_FragColor = vec4( packDepthToRG( fragCoordZ ), 0.0, 1.0 );
	#endif
}`,_M=`#define DISTANCE
varying vec3 vWorldPosition;
#include <common>
#include <batching_pars_vertex>
#include <uv_pars_vertex>
#include <displacementmap_pars_vertex>
#include <morphtarget_pars_vertex>
#include <skinning_pars_vertex>
#include <clipping_planes_pars_vertex>
void main() {
	#include <uv_vertex>
	#include <batching_vertex>
	#include <skinbase_vertex>
	#include <morphinstance_vertex>
	#ifdef USE_DISPLACEMENTMAP
		#include <beginnormal_vertex>
		#include <morphnormal_vertex>
		#include <skinnormal_vertex>
	#endif
	#include <begin_vertex>
	#include <morphtarget_vertex>
	#include <skinning_vertex>
	#include <displacementmap_vertex>
	#include <project_vertex>
	#include <worldpos_vertex>
	#include <clipping_planes_vertex>
	vWorldPosition = worldPosition.xyz;
}`,yM=`#define DISTANCE
uniform vec3 referencePosition;
uniform float nearDistance;
uniform float farDistance;
varying vec3 vWorldPosition;
#include <common>
#include <packing>
#include <uv_pars_fragment>
#include <map_pars_fragment>
#include <alphamap_pars_fragment>
#include <alphatest_pars_fragment>
#include <alphahash_pars_fragment>
#include <clipping_planes_pars_fragment>
void main () {
	vec4 diffuseColor = vec4( 1.0 );
	#include <clipping_planes_fragment>
	#include <map_fragment>
	#include <alphamap_fragment>
	#include <alphatest_fragment>
	#include <alphahash_fragment>
	float dist = length( vWorldPosition - referencePosition );
	dist = ( dist - nearDistance ) / ( farDistance - nearDistance );
	dist = saturate( dist );
	gl_FragColor = packDepthToRGBA( dist );
}`,vM=`varying vec3 vWorldDirection;
#include <common>
void main() {
	vWorldDirection = transformDirection( position, modelMatrix );
	#include <begin_vertex>
	#include <project_vertex>
}`,xM=`uniform sampler2D tEquirect;
varying vec3 vWorldDirection;
#include <common>
void main() {
	vec3 direction = normalize( vWorldDirection );
	vec2 sampleUV = equirectUv( direction );
	gl_FragColor = texture2D( tEquirect, sampleUV );
	#include <tonemapping_fragment>
	#include <colorspace_fragment>
}`,bM=`uniform float scale;
attribute float lineDistance;
varying float vLineDistance;
#include <common>
#include <uv_pars_vertex>
#include <color_pars_vertex>
#include <fog_pars_vertex>
#include <morphtarget_pars_vertex>
#include <logdepthbuf_pars_vertex>
#include <clipping_planes_pars_vertex>
void main() {
	vLineDistance = scale * lineDistance;
	#include <uv_vertex>
	#include <color_vertex>
	#include <morphinstance_vertex>
	#include <morphcolor_vertex>
	#include <begin_vertex>
	#include <morphtarget_vertex>
	#include <project_vertex>
	#include <logdepthbuf_vertex>
	#include <clipping_planes_vertex>
	#include <fog_vertex>
}`,SM=`uniform vec3 diffuse;
uniform float opacity;
uniform float dashSize;
uniform float totalSize;
varying float vLineDistance;
#include <common>
#include <color_pars_fragment>
#include <uv_pars_fragment>
#include <map_pars_fragment>
#include <fog_pars_fragment>
#include <logdepthbuf_pars_fragment>
#include <clipping_planes_pars_fragment>
void main() {
	vec4 diffuseColor = vec4( diffuse, opacity );
	#include <clipping_planes_fragment>
	if ( mod( vLineDistance, totalSize ) > dashSize ) {
		discard;
	}
	vec3 outgoingLight = vec3( 0.0 );
	#include <logdepthbuf_fragment>
	#include <map_fragment>
	#include <color_fragment>
	outgoingLight = diffuseColor.rgb;
	#include <opaque_fragment>
	#include <tonemapping_fragment>
	#include <colorspace_fragment>
	#include <fog_fragment>
	#include <premultiplied_alpha_fragment>
}`,MM=`#include <common>
#include <batching_pars_vertex>
#include <uv_pars_vertex>
#include <envmap_pars_vertex>
#include <color_pars_vertex>
#include <fog_pars_vertex>
#include <morphtarget_pars_vertex>
#include <skinning_pars_vertex>
#include <logdepthbuf_pars_vertex>
#include <clipping_planes_pars_vertex>
void main() {
	#include <uv_vertex>
	#include <color_vertex>
	#include <morphinstance_vertex>
	#include <morphcolor_vertex>
	#include <batching_vertex>
	#if defined ( USE_ENVMAP ) || defined ( USE_SKINNING )
		#include <beginnormal_vertex>
		#include <morphnormal_vertex>
		#include <skinbase_vertex>
		#include <skinnormal_vertex>
		#include <defaultnormal_vertex>
	#endif
	#include <begin_vertex>
	#include <morphtarget_vertex>
	#include <skinning_vertex>
	#include <project_vertex>
	#include <logdepthbuf_vertex>
	#include <clipping_planes_vertex>
	#include <worldpos_vertex>
	#include <envmap_vertex>
	#include <fog_vertex>
}`,EM=`uniform vec3 diffuse;
uniform float opacity;
#ifndef FLAT_SHADED
	varying vec3 vNormal;
#endif
#include <common>
#include <dithering_pars_fragment>
#include <color_pars_fragment>
#include <uv_pars_fragment>
#include <map_pars_fragment>
#include <alphamap_pars_fragment>
#include <alphatest_pars_fragment>
#include <alphahash_pars_fragment>
#include <aomap_pars_fragment>
#include <lightmap_pars_fragment>
#include <envmap_common_pars_fragment>
#include <envmap_pars_fragment>
#include <fog_pars_fragment>
#include <specularmap_pars_fragment>
#include <logdepthbuf_pars_fragment>
#include <clipping_planes_pars_fragment>
void main() {
	vec4 diffuseColor = vec4( diffuse, opacity );
	#include <clipping_planes_fragment>
	#include <logdepthbuf_fragment>
	#include <map_fragment>
	#include <color_fragment>
	#include <alphamap_fragment>
	#include <alphatest_fragment>
	#include <alphahash_fragment>
	#include <specularmap_fragment>
	ReflectedLight reflectedLight = ReflectedLight( vec3( 0.0 ), vec3( 0.0 ), vec3( 0.0 ), vec3( 0.0 ) );
	#ifdef USE_LIGHTMAP
		vec4 lightMapTexel = texture2D( lightMap, vLightMapUv );
		reflectedLight.indirectDiffuse += lightMapTexel.rgb * lightMapIntensity * RECIPROCAL_PI;
	#else
		reflectedLight.indirectDiffuse += vec3( 1.0 );
	#endif
	#include <aomap_fragment>
	reflectedLight.indirectDiffuse *= diffuseColor.rgb;
	vec3 outgoingLight = reflectedLight.indirectDiffuse;
	#include <envmap_fragment>
	#include <opaque_fragment>
	#include <tonemapping_fragment>
	#include <colorspace_fragment>
	#include <fog_fragment>
	#include <premultiplied_alpha_fragment>
	#include <dithering_fragment>
}`,wM=`#define LAMBERT
varying vec3 vViewPosition;
#include <common>
#include <batching_pars_vertex>
#include <uv_pars_vertex>
#include <displacementmap_pars_vertex>
#include <envmap_pars_vertex>
#include <color_pars_vertex>
#include <fog_pars_vertex>
#include <normal_pars_vertex>
#include <morphtarget_pars_vertex>
#include <skinning_pars_vertex>
#include <shadowmap_pars_vertex>
#include <logdepthbuf_pars_vertex>
#include <clipping_planes_pars_vertex>
void main() {
	#include <uv_vertex>
	#include <color_vertex>
	#include <morphinstance_vertex>
	#include <morphcolor_vertex>
	#include <batching_vertex>
	#include <beginnormal_vertex>
	#include <morphnormal_vertex>
	#include <skinbase_vertex>
	#include <skinnormal_vertex>
	#include <defaultnormal_vertex>
	#include <normal_vertex>
	#include <begin_vertex>
	#include <morphtarget_vertex>
	#include <skinning_vertex>
	#include <displacementmap_vertex>
	#include <project_vertex>
	#include <logdepthbuf_vertex>
	#include <clipping_planes_vertex>
	vViewPosition = - mvPosition.xyz;
	#include <worldpos_vertex>
	#include <envmap_vertex>
	#include <shadowmap_vertex>
	#include <fog_vertex>
}`,TM=`#define LAMBERT
uniform vec3 diffuse;
uniform vec3 emissive;
uniform float opacity;
#include <common>
#include <packing>
#include <dithering_pars_fragment>
#include <color_pars_fragment>
#include <uv_pars_fragment>
#include <map_pars_fragment>
#include <alphamap_pars_fragment>
#include <alphatest_pars_fragment>
#include <alphahash_pars_fragment>
#include <aomap_pars_fragment>
#include <lightmap_pars_fragment>
#include <emissivemap_pars_fragment>
#include <envmap_common_pars_fragment>
#include <envmap_pars_fragment>
#include <fog_pars_fragment>
#include <bsdfs>
#include <lights_pars_begin>
#include <normal_pars_fragment>
#include <lights_lambert_pars_fragment>
#include <shadowmap_pars_fragment>
#include <bumpmap_pars_fragment>
#include <normalmap_pars_fragment>
#include <specularmap_pars_fragment>
#include <logdepthbuf_pars_fragment>
#include <clipping_planes_pars_fragment>
void main() {
	vec4 diffuseColor = vec4( diffuse, opacity );
	#include <clipping_planes_fragment>
	ReflectedLight reflectedLight = ReflectedLight( vec3( 0.0 ), vec3( 0.0 ), vec3( 0.0 ), vec3( 0.0 ) );
	vec3 totalEmissiveRadiance = emissive;
	#include <logdepthbuf_fragment>
	#include <map_fragment>
	#include <color_fragment>
	#include <alphamap_fragment>
	#include <alphatest_fragment>
	#include <alphahash_fragment>
	#include <specularmap_fragment>
	#include <normal_fragment_begin>
	#include <normal_fragment_maps>
	#include <emissivemap_fragment>
	#include <lights_lambert_fragment>
	#include <lights_fragment_begin>
	#include <lights_fragment_maps>
	#include <lights_fragment_end>
	#include <aomap_fragment>
	vec3 outgoingLight = reflectedLight.directDiffuse + reflectedLight.indirectDiffuse + totalEmissiveRadiance;
	#include <envmap_fragment>
	#include <opaque_fragment>
	#include <tonemapping_fragment>
	#include <colorspace_fragment>
	#include <fog_fragment>
	#include <premultiplied_alpha_fragment>
	#include <dithering_fragment>
}`,AM=`#define MATCAP
varying vec3 vViewPosition;
#include <common>
#include <batching_pars_vertex>
#include <uv_pars_vertex>
#include <color_pars_vertex>
#include <displacementmap_pars_vertex>
#include <fog_pars_vertex>
#include <normal_pars_vertex>
#include <morphtarget_pars_vertex>
#include <skinning_pars_vertex>
#include <logdepthbuf_pars_vertex>
#include <clipping_planes_pars_vertex>
void main() {
	#include <uv_vertex>
	#include <color_vertex>
	#include <morphinstance_vertex>
	#include <morphcolor_vertex>
	#include <batching_vertex>
	#include <beginnormal_vertex>
	#include <morphnormal_vertex>
	#include <skinbase_vertex>
	#include <skinnormal_vertex>
	#include <defaultnormal_vertex>
	#include <normal_vertex>
	#include <begin_vertex>
	#include <morphtarget_vertex>
	#include <skinning_vertex>
	#include <displacementmap_vertex>
	#include <project_vertex>
	#include <logdepthbuf_vertex>
	#include <clipping_planes_vertex>
	#include <fog_vertex>
	vViewPosition = - mvPosition.xyz;
}`,RM=`#define MATCAP
uniform vec3 diffuse;
uniform float opacity;
uniform sampler2D matcap;
varying vec3 vViewPosition;
#include <common>
#include <dithering_pars_fragment>
#include <color_pars_fragment>
#include <uv_pars_fragment>
#include <map_pars_fragment>
#include <alphamap_pars_fragment>
#include <alphatest_pars_fragment>
#include <alphahash_pars_fragment>
#include <fog_pars_fragment>
#include <normal_pars_fragment>
#include <bumpmap_pars_fragment>
#include <normalmap_pars_fragment>
#include <logdepthbuf_pars_fragment>
#include <clipping_planes_pars_fragment>
void main() {
	vec4 diffuseColor = vec4( diffuse, opacity );
	#include <clipping_planes_fragment>
	#include <logdepthbuf_fragment>
	#include <map_fragment>
	#include <color_fragment>
	#include <alphamap_fragment>
	#include <alphatest_fragment>
	#include <alphahash_fragment>
	#include <normal_fragment_begin>
	#include <normal_fragment_maps>
	vec3 viewDir = normalize( vViewPosition );
	vec3 x = normalize( vec3( viewDir.z, 0.0, - viewDir.x ) );
	vec3 y = cross( viewDir, x );
	vec2 uv = vec2( dot( x, normal ), dot( y, normal ) ) * 0.495 + 0.5;
	#ifdef USE_MATCAP
		vec4 matcapColor = texture2D( matcap, uv );
	#else
		vec4 matcapColor = vec4( vec3( mix( 0.2, 0.8, uv.y ) ), 1.0 );
	#endif
	vec3 outgoingLight = diffuseColor.rgb * matcapColor.rgb;
	#include <opaque_fragment>
	#include <tonemapping_fragment>
	#include <colorspace_fragment>
	#include <fog_fragment>
	#include <premultiplied_alpha_fragment>
	#include <dithering_fragment>
}`,CM=`#define NORMAL
#if defined( FLAT_SHADED ) || defined( USE_BUMPMAP ) || defined( USE_NORMALMAP_TANGENTSPACE )
	varying vec3 vViewPosition;
#endif
#include <common>
#include <batching_pars_vertex>
#include <uv_pars_vertex>
#include <displacementmap_pars_vertex>
#include <normal_pars_vertex>
#include <morphtarget_pars_vertex>
#include <skinning_pars_vertex>
#include <logdepthbuf_pars_vertex>
#include <clipping_planes_pars_vertex>
void main() {
	#include <uv_vertex>
	#include <batching_vertex>
	#include <beginnormal_vertex>
	#include <morphinstance_vertex>
	#include <morphnormal_vertex>
	#include <skinbase_vertex>
	#include <skinnormal_vertex>
	#include <defaultnormal_vertex>
	#include <normal_vertex>
	#include <begin_vertex>
	#include <morphtarget_vertex>
	#include <skinning_vertex>
	#include <displacementmap_vertex>
	#include <project_vertex>
	#include <logdepthbuf_vertex>
	#include <clipping_planes_vertex>
#if defined( FLAT_SHADED ) || defined( USE_BUMPMAP ) || defined( USE_NORMALMAP_TANGENTSPACE )
	vViewPosition = - mvPosition.xyz;
#endif
}`,PM=`#define NORMAL
uniform float opacity;
#if defined( FLAT_SHADED ) || defined( USE_BUMPMAP ) || defined( USE_NORMALMAP_TANGENTSPACE )
	varying vec3 vViewPosition;
#endif
#include <packing>
#include <uv_pars_fragment>
#include <normal_pars_fragment>
#include <bumpmap_pars_fragment>
#include <normalmap_pars_fragment>
#include <logdepthbuf_pars_fragment>
#include <clipping_planes_pars_fragment>
void main() {
	vec4 diffuseColor = vec4( 0.0, 0.0, 0.0, opacity );
	#include <clipping_planes_fragment>
	#include <logdepthbuf_fragment>
	#include <normal_fragment_begin>
	#include <normal_fragment_maps>
	gl_FragColor = vec4( packNormalToRGB( normal ), diffuseColor.a );
	#ifdef OPAQUE
		gl_FragColor.a = 1.0;
	#endif
}`,IM=`#define PHONG
varying vec3 vViewPosition;
#include <common>
#include <batching_pars_vertex>
#include <uv_pars_vertex>
#include <displacementmap_pars_vertex>
#include <envmap_pars_vertex>
#include <color_pars_vertex>
#include <fog_pars_vertex>
#include <normal_pars_vertex>
#include <morphtarget_pars_vertex>
#include <skinning_pars_vertex>
#include <shadowmap_pars_vertex>
#include <logdepthbuf_pars_vertex>
#include <clipping_planes_pars_vertex>
void main() {
	#include <uv_vertex>
	#include <color_vertex>
	#include <morphcolor_vertex>
	#include <batching_vertex>
	#include <beginnormal_vertex>
	#include <morphinstance_vertex>
	#include <morphnormal_vertex>
	#include <skinbase_vertex>
	#include <skinnormal_vertex>
	#include <defaultnormal_vertex>
	#include <normal_vertex>
	#include <begin_vertex>
	#include <morphtarget_vertex>
	#include <skinning_vertex>
	#include <displacementmap_vertex>
	#include <project_vertex>
	#include <logdepthbuf_vertex>
	#include <clipping_planes_vertex>
	vViewPosition = - mvPosition.xyz;
	#include <worldpos_vertex>
	#include <envmap_vertex>
	#include <shadowmap_vertex>
	#include <fog_vertex>
}`,DM=`#define PHONG
uniform vec3 diffuse;
uniform vec3 emissive;
uniform vec3 specular;
uniform float shininess;
uniform float opacity;
#include <common>
#include <packing>
#include <dithering_pars_fragment>
#include <color_pars_fragment>
#include <uv_pars_fragment>
#include <map_pars_fragment>
#include <alphamap_pars_fragment>
#include <alphatest_pars_fragment>
#include <alphahash_pars_fragment>
#include <aomap_pars_fragment>
#include <lightmap_pars_fragment>
#include <emissivemap_pars_fragment>
#include <envmap_common_pars_fragment>
#include <envmap_pars_fragment>
#include <fog_pars_fragment>
#include <bsdfs>
#include <lights_pars_begin>
#include <normal_pars_fragment>
#include <lights_phong_pars_fragment>
#include <shadowmap_pars_fragment>
#include <bumpmap_pars_fragment>
#include <normalmap_pars_fragment>
#include <specularmap_pars_fragment>
#include <logdepthbuf_pars_fragment>
#include <clipping_planes_pars_fragment>
void main() {
	vec4 diffuseColor = vec4( diffuse, opacity );
	#include <clipping_planes_fragment>
	ReflectedLight reflectedLight = ReflectedLight( vec3( 0.0 ), vec3( 0.0 ), vec3( 0.0 ), vec3( 0.0 ) );
	vec3 totalEmissiveRadiance = emissive;
	#include <logdepthbuf_fragment>
	#include <map_fragment>
	#include <color_fragment>
	#include <alphamap_fragment>
	#include <alphatest_fragment>
	#include <alphahash_fragment>
	#include <specularmap_fragment>
	#include <normal_fragment_begin>
	#include <normal_fragment_maps>
	#include <emissivemap_fragment>
	#include <lights_phong_fragment>
	#include <lights_fragment_begin>
	#include <lights_fragment_maps>
	#include <lights_fragment_end>
	#include <aomap_fragment>
	vec3 outgoingLight = reflectedLight.directDiffuse + reflectedLight.indirectDiffuse + reflectedLight.directSpecular + reflectedLight.indirectSpecular + totalEmissiveRadiance;
	#include <envmap_fragment>
	#include <opaque_fragment>
	#include <tonemapping_fragment>
	#include <colorspace_fragment>
	#include <fog_fragment>
	#include <premultiplied_alpha_fragment>
	#include <dithering_fragment>
}`,NM=`#define STANDARD
varying vec3 vViewPosition;
#ifdef USE_TRANSMISSION
	varying vec3 vWorldPosition;
#endif
#include <common>
#include <batching_pars_vertex>
#include <uv_pars_vertex>
#include <displacementmap_pars_vertex>
#include <color_pars_vertex>
#include <fog_pars_vertex>
#include <normal_pars_vertex>
#include <morphtarget_pars_vertex>
#include <skinning_pars_vertex>
#include <shadowmap_pars_vertex>
#include <logdepthbuf_pars_vertex>
#include <clipping_planes_pars_vertex>
void main() {
	#include <uv_vertex>
	#include <color_vertex>
	#include <morphinstance_vertex>
	#include <morphcolor_vertex>
	#include <batching_vertex>
	#include <beginnormal_vertex>
	#include <morphnormal_vertex>
	#include <skinbase_vertex>
	#include <skinnormal_vertex>
	#include <defaultnormal_vertex>
	#include <normal_vertex>
	#include <begin_vertex>
	#include <morphtarget_vertex>
	#include <skinning_vertex>
	#include <displacementmap_vertex>
	#include <project_vertex>
	#include <logdepthbuf_vertex>
	#include <clipping_planes_vertex>
	vViewPosition = - mvPosition.xyz;
	#include <worldpos_vertex>
	#include <shadowmap_vertex>
	#include <fog_vertex>
#ifdef USE_TRANSMISSION
	vWorldPosition = worldPosition.xyz;
#endif
}`,LM=`#define STANDARD
#ifdef PHYSICAL
	#define IOR
	#define USE_SPECULAR
#endif
uniform vec3 diffuse;
uniform vec3 emissive;
uniform float roughness;
uniform float metalness;
uniform float opacity;
#ifdef IOR
	uniform float ior;
#endif
#ifdef USE_SPECULAR
	uniform float specularIntensity;
	uniform vec3 specularColor;
	#ifdef USE_SPECULAR_COLORMAP
		uniform sampler2D specularColorMap;
	#endif
	#ifdef USE_SPECULAR_INTENSITYMAP
		uniform sampler2D specularIntensityMap;
	#endif
#endif
#ifdef USE_CLEARCOAT
	uniform float clearcoat;
	uniform float clearcoatRoughness;
#endif
#ifdef USE_DISPERSION
	uniform float dispersion;
#endif
#ifdef USE_IRIDESCENCE
	uniform float iridescence;
	uniform float iridescenceIOR;
	uniform float iridescenceThicknessMinimum;
	uniform float iridescenceThicknessMaximum;
#endif
#ifdef USE_SHEEN
	uniform vec3 sheenColor;
	uniform float sheenRoughness;
	#ifdef USE_SHEEN_COLORMAP
		uniform sampler2D sheenColorMap;
	#endif
	#ifdef USE_SHEEN_ROUGHNESSMAP
		uniform sampler2D sheenRoughnessMap;
	#endif
#endif
#ifdef USE_ANISOTROPY
	uniform vec2 anisotropyVector;
	#ifdef USE_ANISOTROPYMAP
		uniform sampler2D anisotropyMap;
	#endif
#endif
varying vec3 vViewPosition;
#include <common>
#include <packing>
#include <dithering_pars_fragment>
#include <color_pars_fragment>
#include <uv_pars_fragment>
#include <map_pars_fragment>
#include <alphamap_pars_fragment>
#include <alphatest_pars_fragment>
#include <alphahash_pars_fragment>
#include <aomap_pars_fragment>
#include <lightmap_pars_fragment>
#include <emissivemap_pars_fragment>
#include <iridescence_fragment>
#include <cube_uv_reflection_fragment>
#include <envmap_common_pars_fragment>
#include <envmap_physical_pars_fragment>
#include <fog_pars_fragment>
#include <lights_pars_begin>
#include <normal_pars_fragment>
#include <lights_physical_pars_fragment>
#include <transmission_pars_fragment>
#include <shadowmap_pars_fragment>
#include <bumpmap_pars_fragment>
#include <normalmap_pars_fragment>
#include <clearcoat_pars_fragment>
#include <iridescence_pars_fragment>
#include <roughnessmap_pars_fragment>
#include <metalnessmap_pars_fragment>
#include <logdepthbuf_pars_fragment>
#include <clipping_planes_pars_fragment>
void main() {
	vec4 diffuseColor = vec4( diffuse, opacity );
	#include <clipping_planes_fragment>
	ReflectedLight reflectedLight = ReflectedLight( vec3( 0.0 ), vec3( 0.0 ), vec3( 0.0 ), vec3( 0.0 ) );
	vec3 totalEmissiveRadiance = emissive;
	#include <logdepthbuf_fragment>
	#include <map_fragment>
	#include <color_fragment>
	#include <alphamap_fragment>
	#include <alphatest_fragment>
	#include <alphahash_fragment>
	#include <roughnessmap_fragment>
	#include <metalnessmap_fragment>
	#include <normal_fragment_begin>
	#include <normal_fragment_maps>
	#include <clearcoat_normal_fragment_begin>
	#include <clearcoat_normal_fragment_maps>
	#include <emissivemap_fragment>
	#include <lights_physical_fragment>
	#include <lights_fragment_begin>
	#include <lights_fragment_maps>
	#include <lights_fragment_end>
	#include <aomap_fragment>
	vec3 totalDiffuse = reflectedLight.directDiffuse + reflectedLight.indirectDiffuse;
	vec3 totalSpecular = reflectedLight.directSpecular + reflectedLight.indirectSpecular;
	#include <transmission_fragment>
	vec3 outgoingLight = totalDiffuse + totalSpecular + totalEmissiveRadiance;
	#ifdef USE_SHEEN
		float sheenEnergyComp = 1.0 - 0.157 * max3( material.sheenColor );
		outgoingLight = outgoingLight * sheenEnergyComp + sheenSpecularDirect + sheenSpecularIndirect;
	#endif
	#ifdef USE_CLEARCOAT
		float dotNVcc = saturate( dot( geometryClearcoatNormal, geometryViewDir ) );
		vec3 Fcc = F_Schlick( material.clearcoatF0, material.clearcoatF90, dotNVcc );
		outgoingLight = outgoingLight * ( 1.0 - material.clearcoat * Fcc ) + ( clearcoatSpecularDirect + clearcoatSpecularIndirect ) * material.clearcoat;
	#endif
	#include <opaque_fragment>
	#include <tonemapping_fragment>
	#include <colorspace_fragment>
	#include <fog_fragment>
	#include <premultiplied_alpha_fragment>
	#include <dithering_fragment>
}`,UM=`#define TOON
varying vec3 vViewPosition;
#include <common>
#include <batching_pars_vertex>
#include <uv_pars_vertex>
#include <displacementmap_pars_vertex>
#include <color_pars_vertex>
#include <fog_pars_vertex>
#include <normal_pars_vertex>
#include <morphtarget_pars_vertex>
#include <skinning_pars_vertex>
#include <shadowmap_pars_vertex>
#include <logdepthbuf_pars_vertex>
#include <clipping_planes_pars_vertex>
void main() {
	#include <uv_vertex>
	#include <color_vertex>
	#include <morphinstance_vertex>
	#include <morphcolor_vertex>
	#include <batching_vertex>
	#include <beginnormal_vertex>
	#include <morphnormal_vertex>
	#include <skinbase_vertex>
	#include <skinnormal_vertex>
	#include <defaultnormal_vertex>
	#include <normal_vertex>
	#include <begin_vertex>
	#include <morphtarget_vertex>
	#include <skinning_vertex>
	#include <displacementmap_vertex>
	#include <project_vertex>
	#include <logdepthbuf_vertex>
	#include <clipping_planes_vertex>
	vViewPosition = - mvPosition.xyz;
	#include <worldpos_vertex>
	#include <shadowmap_vertex>
	#include <fog_vertex>
}`,OM=`#define TOON
uniform vec3 diffuse;
uniform vec3 emissive;
uniform float opacity;
#include <common>
#include <packing>
#include <dithering_pars_fragment>
#include <color_pars_fragment>
#include <uv_pars_fragment>
#include <map_pars_fragment>
#include <alphamap_pars_fragment>
#include <alphatest_pars_fragment>
#include <alphahash_pars_fragment>
#include <aomap_pars_fragment>
#include <lightmap_pars_fragment>
#include <emissivemap_pars_fragment>
#include <gradientmap_pars_fragment>
#include <fog_pars_fragment>
#include <bsdfs>
#include <lights_pars_begin>
#include <normal_pars_fragment>
#include <lights_toon_pars_fragment>
#include <shadowmap_pars_fragment>
#include <bumpmap_pars_fragment>
#include <normalmap_pars_fragment>
#include <logdepthbuf_pars_fragment>
#include <clipping_planes_pars_fragment>
void main() {
	vec4 diffuseColor = vec4( diffuse, opacity );
	#include <clipping_planes_fragment>
	ReflectedLight reflectedLight = ReflectedLight( vec3( 0.0 ), vec3( 0.0 ), vec3( 0.0 ), vec3( 0.0 ) );
	vec3 totalEmissiveRadiance = emissive;
	#include <logdepthbuf_fragment>
	#include <map_fragment>
	#include <color_fragment>
	#include <alphamap_fragment>
	#include <alphatest_fragment>
	#include <alphahash_fragment>
	#include <normal_fragment_begin>
	#include <normal_fragment_maps>
	#include <emissivemap_fragment>
	#include <lights_toon_fragment>
	#include <lights_fragment_begin>
	#include <lights_fragment_maps>
	#include <lights_fragment_end>
	#include <aomap_fragment>
	vec3 outgoingLight = reflectedLight.directDiffuse + reflectedLight.indirectDiffuse + totalEmissiveRadiance;
	#include <opaque_fragment>
	#include <tonemapping_fragment>
	#include <colorspace_fragment>
	#include <fog_fragment>
	#include <premultiplied_alpha_fragment>
	#include <dithering_fragment>
}`,FM=`uniform float size;
uniform float scale;
#include <common>
#include <color_pars_vertex>
#include <fog_pars_vertex>
#include <morphtarget_pars_vertex>
#include <logdepthbuf_pars_vertex>
#include <clipping_planes_pars_vertex>
#ifdef USE_POINTS_UV
	varying vec2 vUv;
	uniform mat3 uvTransform;
#endif
void main() {
	#ifdef USE_POINTS_UV
		vUv = ( uvTransform * vec3( uv, 1 ) ).xy;
	#endif
	#include <color_vertex>
	#include <morphinstance_vertex>
	#include <morphcolor_vertex>
	#include <begin_vertex>
	#include <morphtarget_vertex>
	#include <project_vertex>
	gl_PointSize = size;
	#ifdef USE_SIZEATTENUATION
		bool isPerspective = isPerspectiveMatrix( projectionMatrix );
		if ( isPerspective ) gl_PointSize *= ( scale / - mvPosition.z );
	#endif
	#include <logdepthbuf_vertex>
	#include <clipping_planes_vertex>
	#include <worldpos_vertex>
	#include <fog_vertex>
}`,kM=`uniform vec3 diffuse;
uniform float opacity;
#include <common>
#include <color_pars_fragment>
#include <map_particle_pars_fragment>
#include <alphatest_pars_fragment>
#include <alphahash_pars_fragment>
#include <fog_pars_fragment>
#include <logdepthbuf_pars_fragment>
#include <clipping_planes_pars_fragment>
void main() {
	vec4 diffuseColor = vec4( diffuse, opacity );
	#include <clipping_planes_fragment>
	vec3 outgoingLight = vec3( 0.0 );
	#include <logdepthbuf_fragment>
	#include <map_particle_fragment>
	#include <color_fragment>
	#include <alphatest_fragment>
	#include <alphahash_fragment>
	outgoingLight = diffuseColor.rgb;
	#include <opaque_fragment>
	#include <tonemapping_fragment>
	#include <colorspace_fragment>
	#include <fog_fragment>
	#include <premultiplied_alpha_fragment>
}`,BM=`#include <common>
#include <batching_pars_vertex>
#include <fog_pars_vertex>
#include <morphtarget_pars_vertex>
#include <skinning_pars_vertex>
#include <logdepthbuf_pars_vertex>
#include <shadowmap_pars_vertex>
void main() {
	#include <batching_vertex>
	#include <beginnormal_vertex>
	#include <morphinstance_vertex>
	#include <morphnormal_vertex>
	#include <skinbase_vertex>
	#include <skinnormal_vertex>
	#include <defaultnormal_vertex>
	#include <begin_vertex>
	#include <morphtarget_vertex>
	#include <skinning_vertex>
	#include <project_vertex>
	#include <logdepthbuf_vertex>
	#include <worldpos_vertex>
	#include <shadowmap_vertex>
	#include <fog_vertex>
}`,zM=`uniform vec3 color;
uniform float opacity;
#include <common>
#include <packing>
#include <fog_pars_fragment>
#include <bsdfs>
#include <lights_pars_begin>
#include <logdepthbuf_pars_fragment>
#include <shadowmap_pars_fragment>
#include <shadowmask_pars_fragment>
void main() {
	#include <logdepthbuf_fragment>
	gl_FragColor = vec4( color, opacity * ( 1.0 - getShadowMask() ) );
	#include <tonemapping_fragment>
	#include <colorspace_fragment>
	#include <fog_fragment>
}`,VM=`uniform float rotation;
uniform vec2 center;
#include <common>
#include <uv_pars_vertex>
#include <fog_pars_vertex>
#include <logdepthbuf_pars_vertex>
#include <clipping_planes_pars_vertex>
void main() {
	#include <uv_vertex>
	vec4 mvPosition = modelViewMatrix[ 3 ];
	vec2 scale = vec2( length( modelMatrix[ 0 ].xyz ), length( modelMatrix[ 1 ].xyz ) );
	#ifndef USE_SIZEATTENUATION
		bool isPerspective = isPerspectiveMatrix( projectionMatrix );
		if ( isPerspective ) scale *= - mvPosition.z;
	#endif
	vec2 alignedPosition = ( position.xy - ( center - vec2( 0.5 ) ) ) * scale;
	vec2 rotatedPosition;
	rotatedPosition.x = cos( rotation ) * alignedPosition.x - sin( rotation ) * alignedPosition.y;
	rotatedPosition.y = sin( rotation ) * alignedPosition.x + cos( rotation ) * alignedPosition.y;
	mvPosition.xy += rotatedPosition;
	gl_Position = projectionMatrix * mvPosition;
	#include <logdepthbuf_vertex>
	#include <clipping_planes_vertex>
	#include <fog_vertex>
}`,$M=`uniform vec3 diffuse;
uniform float opacity;
#include <common>
#include <uv_pars_fragment>
#include <map_pars_fragment>
#include <alphamap_pars_fragment>
#include <alphatest_pars_fragment>
#include <alphahash_pars_fragment>
#include <fog_pars_fragment>
#include <logdepthbuf_pars_fragment>
#include <clipping_planes_pars_fragment>
void main() {
	vec4 diffuseColor = vec4( diffuse, opacity );
	#include <clipping_planes_fragment>
	vec3 outgoingLight = vec3( 0.0 );
	#include <logdepthbuf_fragment>
	#include <map_fragment>
	#include <alphamap_fragment>
	#include <alphatest_fragment>
	#include <alphahash_fragment>
	outgoingLight = diffuseColor.rgb;
	#include <opaque_fragment>
	#include <tonemapping_fragment>
	#include <colorspace_fragment>
	#include <fog_fragment>
}`,We={alphahash_fragment:ub,alphahash_pars_fragment:hb,alphamap_fragment:db,alphamap_pars_fragment:fb,alphatest_fragment:pb,alphatest_pars_fragment:mb,aomap_fragment:gb,aomap_pars_fragment:_b,batching_pars_vertex:yb,batching_vertex:vb,begin_vertex:xb,beginnormal_vertex:bb,bsdfs:Sb,iridescence_fragment:Mb,bumpmap_pars_fragment:Eb,clipping_planes_fragment:wb,clipping_planes_pars_fragment:Tb,clipping_planes_pars_vertex:Ab,clipping_planes_vertex:Rb,color_fragment:Cb,color_pars_fragment:Pb,color_pars_vertex:Ib,color_vertex:Db,common:Nb,cube_uv_reflection_fragment:Lb,defaultnormal_vertex:Ub,displacementmap_pars_vertex:Ob,displacementmap_vertex:Fb,emissivemap_fragment:kb,emissivemap_pars_fragment:Bb,colorspace_fragment:zb,colorspace_pars_fragment:Vb,envmap_fragment:$b,envmap_common_pars_fragment:Hb,envmap_pars_fragment:Gb,envmap_pars_vertex:Wb,envmap_physical_pars_fragment:nS,envmap_vertex:qb,fog_vertex:Xb,fog_pars_vertex:jb,fog_fragment:Yb,fog_pars_fragment:Zb,gradientmap_pars_fragment:Kb,lightmap_pars_fragment:Jb,lights_lambert_fragment:Qb,lights_lambert_pars_fragment:eS,lights_pars_begin:tS,lights_toon_fragment:iS,lights_toon_pars_fragment:rS,lights_phong_fragment:sS,lights_phong_pars_fragment:oS,lights_physical_fragment:aS,lights_physical_pars_fragment:cS,lights_fragment_begin:lS,lights_fragment_maps:uS,lights_fragment_end:hS,logdepthbuf_fragment:dS,logdepthbuf_pars_fragment:fS,logdepthbuf_pars_vertex:pS,logdepthbuf_vertex:mS,map_fragment:gS,map_pars_fragment:_S,map_particle_fragment:yS,map_particle_pars_fragment:vS,metalnessmap_fragment:xS,metalnessmap_pars_fragment:bS,morphinstance_vertex:SS,morphcolor_vertex:MS,morphnormal_vertex:ES,morphtarget_pars_vertex:wS,morphtarget_vertex:TS,normal_fragment_begin:AS,normal_fragment_maps:RS,normal_pars_fragment:CS,normal_pars_vertex:PS,normal_vertex:IS,normalmap_pars_fragment:DS,clearcoat_normal_fragment_begin:NS,clearcoat_normal_fragment_maps:LS,clearcoat_pars_fragment:US,iridescence_pars_fragment:OS,opaque_fragment:FS,packing:kS,premultiplied_alpha_fragment:BS,project_vertex:zS,dithering_fragment:VS,dithering_pars_fragment:$S,roughnessmap_fragment:HS,roughnessmap_pars_fragment:GS,shadowmap_pars_fragment:WS,shadowmap_pars_vertex:qS,shadowmap_vertex:XS,shadowmask_pars_fragment:jS,skinbase_vertex:YS,skinning_pars_vertex:ZS,skinning_vertex:KS,skinnormal_vertex:JS,specularmap_fragment:QS,specularmap_pars_fragment:eM,tonemapping_fragment:tM,tonemapping_pars_fragment:nM,transmission_fragment:iM,transmission_pars_fragment:rM,uv_pars_fragment:sM,uv_pars_vertex:oM,uv_vertex:aM,worldpos_vertex:cM,background_vert:lM,background_frag:uM,backgroundCube_vert:hM,backgroundCube_frag:dM,cube_vert:fM,cube_frag:pM,depth_vert:mM,depth_frag:gM,distanceRGBA_vert:_M,distanceRGBA_frag:yM,equirect_vert:vM,equirect_frag:xM,linedashed_vert:bM,linedashed_frag:SM,meshbasic_vert:MM,meshbasic_frag:EM,meshlambert_vert:wM,meshlambert_frag:TM,meshmatcap_vert:AM,meshmatcap_frag:RM,meshnormal_vert:CM,meshnormal_frag:PM,meshphong_vert:IM,meshphong_frag:DM,meshphysical_vert:NM,meshphysical_frag:LM,meshtoon_vert:UM,meshtoon_frag:OM,points_vert:FM,points_frag:kM,shadow_vert:BM,shadow_frag:zM,sprite_vert:VM,sprite_frag:$M},oe={common:{diffuse:{value:new Je(16777215)},opacity:{value:1},map:{value:null},mapTransform:{value:new ze},alphaMap:{value:null},alphaMapTransform:{value:new ze},alphaTest:{value:0}},specularmap:{specularMap:{value:null},specularMapTransform:{value:new ze}},envmap:{envMap:{value:null},envMapRotation:{value:new ze},flipEnvMap:{value:-1},reflectivity:{value:1},ior:{value:1.5},refractionRatio:{value:.98}},aomap:{aoMap:{value:null},aoMapIntensity:{value:1},aoMapTransform:{value:new ze}},lightmap:{lightMap:{value:null},lightMapIntensity:{value:1},lightMapTransform:{value:new ze}},bumpmap:{bumpMap:{value:null},bumpMapTransform:{value:new ze},bumpScale:{value:1}},normalmap:{normalMap:{value:null},normalMapTransform:{value:new ze},normalScale:{value:new Re(1,1)}},displacementmap:{displacementMap:{value:null},displacementMapTransform:{value:new ze},displacementScale:{value:1},displacementBias:{value:0}},emissivemap:{emissiveMap:{value:null},emissiveMapTransform:{value:new ze}},metalnessmap:{metalnessMap:{value:null},metalnessMapTransform:{value:new ze}},roughnessmap:{roughnessMap:{value:null},roughnessMapTransform:{value:new ze}},gradientmap:{gradientMap:{value:null}},fog:{fogDensity:{value:25e-5},fogNear:{value:1},fogFar:{value:2e3},fogColor:{value:new Je(16777215)}},lights:{ambientLightColor:{value:[]},lightProbe:{value:[]},directionalLights:{value:[],properties:{direction:{},color:{}}},directionalLightShadows:{value:[],properties:{shadowIntensity:1,shadowBias:{},shadowNormalBias:{},shadowRadius:{},shadowMapSize:{}}},directionalShadowMap:{value:[]},directionalShadowMatrix:{value:[]},spotLights:{value:[],properties:{color:{},position:{},direction:{},distance:{},coneCos:{},penumbraCos:{},decay:{}}},spotLightShadows:{value:[],properties:{shadowIntensity:1,shadowBias:{},shadowNormalBias:{},shadowRadius:{},shadowMapSize:{}}},spotLightMap:{value:[]},spotShadowMap:{value:[]},spotLightMatrix:{value:[]},pointLights:{value:[],properties:{color:{},position:{},decay:{},distance:{}}},pointLightShadows:{value:[],properties:{shadowIntensity:1,shadowBias:{},shadowNormalBias:{},shadowRadius:{},shadowMapSize:{},shadowCameraNear:{},shadowCameraFar:{}}},pointShadowMap:{value:[]},pointShadowMatrix:{value:[]},hemisphereLights:{value:[],properties:{direction:{},skyColor:{},groundColor:{}}},rectAreaLights:{value:[],properties:{color:{},position:{},width:{},height:{}}},ltc_1:{value:null},ltc_2:{value:null}},points:{diffuse:{value:new Je(16777215)},opacity:{value:1},size:{value:1},scale:{value:1},map:{value:null},alphaMap:{value:null},alphaMapTransform:{value:new ze},alphaTest:{value:0},uvTransform:{value:new ze}},sprite:{diffuse:{value:new Je(16777215)},opacity:{value:1},center:{value:new Re(.5,.5)},rotation:{value:0},map:{value:null},mapTransform:{value:new ze},alphaMap:{value:null},alphaMapTransform:{value:new ze},alphaTest:{value:0}}},_i={basic:{uniforms:en([oe.common,oe.specularmap,oe.envmap,oe.aomap,oe.lightmap,oe.fog]),vertexShader:We.meshbasic_vert,fragmentShader:We.meshbasic_frag},lambert:{uniforms:en([oe.common,oe.specularmap,oe.envmap,oe.aomap,oe.lightmap,oe.emissivemap,oe.bumpmap,oe.normalmap,oe.displacementmap,oe.fog,oe.lights,{emissive:{value:new Je(0)}}]),vertexShader:We.meshlambert_vert,fragmentShader:We.meshlambert_frag},phong:{uniforms:en([oe.common,oe.specularmap,oe.envmap,oe.aomap,oe.lightmap,oe.emissivemap,oe.bumpmap,oe.normalmap,oe.displacementmap,oe.fog,oe.lights,{emissive:{value:new Je(0)},specular:{value:new Je(1118481)},shininess:{value:30}}]),vertexShader:We.meshphong_vert,fragmentShader:We.meshphong_frag},standard:{uniforms:en([oe.common,oe.envmap,oe.aomap,oe.lightmap,oe.emissivemap,oe.bumpmap,oe.normalmap,oe.displacementmap,oe.roughnessmap,oe.metalnessmap,oe.fog,oe.lights,{emissive:{value:new Je(0)},roughness:{value:1},metalness:{value:0},envMapIntensity:{value:1}}]),vertexShader:We.meshphysical_vert,fragmentShader:We.meshphysical_frag},toon:{uniforms:en([oe.common,oe.aomap,oe.lightmap,oe.emissivemap,oe.bumpmap,oe.normalmap,oe.displacementmap,oe.gradientmap,oe.fog,oe.lights,{emissive:{value:new Je(0)}}]),vertexShader:We.meshtoon_vert,fragmentShader:We.meshtoon_frag},matcap:{uniforms:en([oe.common,oe.bumpmap,oe.normalmap,oe.displacementmap,oe.fog,{matcap:{value:null}}]),vertexShader:We.meshmatcap_vert,fragmentShader:We.meshmatcap_frag},points:{uniforms:en([oe.points,oe.fog]),vertexShader:We.points_vert,fragmentShader:We.points_frag},dashed:{uniforms:en([oe.common,oe.fog,{scale:{value:1},dashSize:{value:1},totalSize:{value:2}}]),vertexShader:We.linedashed_vert,fragmentShader:We.linedashed_frag},depth:{uniforms:en([oe.common,oe.displacementmap]),vertexShader:We.depth_vert,fragmentShader:We.depth_frag},normal:{uniforms:en([oe.common,oe.bumpmap,oe.normalmap,oe.displacementmap,{opacity:{value:1}}]),vertexShader:We.meshnormal_vert,fragmentShader:We.meshnormal_frag},sprite:{uniforms:en([oe.sprite,oe.fog]),vertexShader:We.sprite_vert,fragmentShader:We.sprite_frag},background:{uniforms:{uvTransform:{value:new ze},t2D:{value:null},backgroundIntensity:{value:1}},vertexShader:We.background_vert,fragmentShader:We.background_frag},backgroundCube:{uniforms:{envMap:{value:null},flipEnvMap:{value:-1},backgroundBlurriness:{value:0},backgroundIntensity:{value:1},backgroundRotation:{value:new ze}},vertexShader:We.backgroundCube_vert,fragmentShader:We.backgroundCube_frag},cube:{uniforms:{tCube:{value:null},tFlip:{value:-1},opacity:{value:1}},vertexShader:We.cube_vert,fragmentShader:We.cube_frag},equirect:{uniforms:{tEquirect:{value:null}},vertexShader:We.equirect_vert,fragmentShader:We.equirect_frag},distanceRGBA:{uniforms:en([oe.common,oe.displacementmap,{referencePosition:{value:new D},nearDistance:{value:1},farDistance:{value:1e3}}]),vertexShader:We.distanceRGBA_vert,fragmentShader:We.distanceRGBA_frag},shadow:{uniforms:en([oe.lights,oe.fog,{color:{value:new Je(0)},opacity:{value:1}}]),vertexShader:We.shadow_vert,fragmentShader:We.shadow_frag}};_i.physical={uniforms:en([_i.standard.uniforms,{clearcoat:{value:0},clearcoatMap:{value:null},clearcoatMapTransform:{value:new ze},clearcoatNormalMap:{value:null},clearcoatNormalMapTransform:{value:new ze},clearcoatNormalScale:{value:new Re(1,1)},clearcoatRoughness:{value:0},clearcoatRoughnessMap:{value:null},clearcoatRoughnessMapTransform:{value:new ze},dispersion:{value:0},iridescence:{value:0},iridescenceMap:{value:null},iridescenceMapTransform:{value:new ze},iridescenceIOR:{value:1.3},iridescenceThicknessMinimum:{value:100},iridescenceThicknessMaximum:{value:400},iridescenceThicknessMap:{value:null},iridescenceThicknessMapTransform:{value:new ze},sheen:{value:0},sheenColor:{value:new Je(0)},sheenColorMap:{value:null},sheenColorMapTransform:{value:new ze},sheenRoughness:{value:1},sheenRoughnessMap:{value:null},sheenRoughnessMapTransform:{value:new ze},transmission:{value:0},transmissionMap:{value:null},transmissionMapTransform:{value:new ze},transmissionSamplerSize:{value:new Re},transmissionSamplerMap:{value:null},thickness:{value:0},thicknessMap:{value:null},thicknessMapTransform:{value:new ze},attenuationDistance:{value:0},attenuationColor:{value:new Je(0)},specularColor:{value:new Je(1,1,1)},specularColorMap:{value:null},specularColorMapTransform:{value:new ze},specularIntensity:{value:1},specularIntensityMap:{value:null},specularIntensityMapTransform:{value:new ze},anisotropyVector:{value:new Re},anisotropyMap:{value:null},anisotropyMapTransform:{value:new ze}}]),vertexShader:We.meshphysical_vert,fragmentShader:We.meshphysical_frag};var ql={r:0,b:0,g:0},$r=new fi,HM=new dt;function GM(n,e,t,i,r,s,o){let a=new Je(0),c=s===!0?0:1,l,u,d=null,f=0,p=null;function _(x){let v=x.isScene===!0?x.background:null;return v&&v.isTexture&&(v=(x.backgroundBlurriness>0?t:e).get(v)),v}function g(x){let v=!1,w=_(x);w===null?h(a,c):w&&w.isColor&&(h(w,1),v=!0);let A=n.xr.getEnvironmentBlendMode();A==="additive"?i.buffers.color.setClear(0,0,0,1,o):A==="alpha-blend"&&i.buffers.color.setClear(0,0,0,0,o),(n.autoClear||v)&&(i.buffers.depth.setTest(!0),i.buffers.depth.setMask(!0),i.buffers.color.setMask(!0),n.clear(n.autoClearColor,n.autoClearDepth,n.autoClearStencil))}function m(x,v){let w=_(v);w&&(w.isCubeTexture||w.mapping===Qo)?(u===void 0&&(u=new qt(new ir(1,1,1),new ei({name:"BackgroundCubeMaterial",uniforms:Vr(_i.backgroundCube.uniforms),vertexShader:_i.backgroundCube.vertexShader,fragmentShader:_i.backgroundCube.fragmentShader,side:hn,depthTest:!1,depthWrite:!1,fog:!1,allowOverride:!1})),u.geometry.deleteAttribute("normal"),u.geometry.deleteAttribute("uv"),u.onBeforeRender=function(A,C,N){this.matrixWorld.copyPosition(N.matrixWorld)},Object.defineProperty(u.material,"envMap",{get:function(){return this.uniforms.envMap.value}}),r.update(u)),$r.copy(v.backgroundRotation),$r.x*=-1,$r.y*=-1,$r.z*=-1,w.isCubeTexture&&w.isRenderTargetTexture===!1&&($r.y*=-1,$r.z*=-1),u.material.uniforms.envMap.value=w,u.material.uniforms.flipEnvMap.value=w.isCubeTexture&&w.isRenderTargetTexture===!1?-1:1,u.material.uniforms.backgroundBlurriness.value=v.backgroundBlurriness,u.material.uniforms.backgroundIntensity.value=v.backgroundIntensity,u.material.uniforms.backgroundRotation.value.setFromMatrix4(HM.makeRotationFromEuler($r)),u.material.toneMapped=rt.getTransfer(w.colorSpace)!==ht,(d!==w||f!==w.version||p!==n.toneMapping)&&(u.material.needsUpdate=!0,d=w,f=w.version,p=n.toneMapping),u.layers.enableAll(),x.unshift(u,u.geometry,u.material,0,0,null)):w&&w.isTexture&&(l===void 0&&(l=new qt(new Fr(2,2),new ei({name:"BackgroundMaterial",uniforms:Vr(_i.background.uniforms),vertexShader:_i.background.vertexShader,fragmentShader:_i.background.fragmentShader,side:Ni,depthTest:!1,depthWrite:!1,fog:!1,allowOverride:!1})),l.geometry.deleteAttribute("normal"),Object.defineProperty(l.material,"map",{get:function(){return this.uniforms.t2D.value}}),r.update(l)),l.material.uniforms.t2D.value=w,l.material.uniforms.backgroundIntensity.value=v.backgroundIntensity,l.material.toneMapped=rt.getTransfer(w.colorSpace)!==ht,w.matrixAutoUpdate===!0&&w.updateMatrix(),l.material.uniforms.uvTransform.value.copy(w.matrix),(d!==w||f!==w.version||p!==n.toneMapping)&&(l.material.needsUpdate=!0,d=w,f=w.version,p=n.toneMapping),l.layers.enableAll(),x.unshift(l,l.geometry,l.material,0,0,null))}function h(x,v){x.getRGB(ql,Yh(n)),i.buffers.color.setClear(ql.r,ql.g,ql.b,v,o)}function y(){u!==void 0&&(u.geometry.dispose(),u.material.dispose(),u=void 0),l!==void 0&&(l.geometry.dispose(),l.material.dispose(),l=void 0)}return{getClearColor:function(){return a},setClearColor:function(x,v=1){a.set(x),c=v,h(a,c)},getClearAlpha:function(){return c},setClearAlpha:function(x){c=x,h(a,c)},render:g,addToRenderList:m,dispose:y}}function WM(n,e){let t=n.getParameter(n.MAX_VERTEX_ATTRIBS),i={},r=f(null),s=r,o=!1;function a(E,P,F,z,G){let j=!1,W=d(z,F,P);s!==W&&(s=W,l(s.object)),j=p(E,z,F,G),j&&_(E,z,F,G),G!==null&&e.update(G,n.ELEMENT_ARRAY_BUFFER),(j||o)&&(o=!1,v(E,P,F,z),G!==null&&n.bindBuffer(n.ELEMENT_ARRAY_BUFFER,e.get(G).buffer))}function c(){return n.createVertexArray()}function l(E){return n.bindVertexArray(E)}function u(E){return n.deleteVertexArray(E)}function d(E,P,F){let z=F.wireframe===!0,G=i[E.id];G===void 0&&(G={},i[E.id]=G);let j=G[P.id];j===void 0&&(j={},G[P.id]=j);let W=j[z];return W===void 0&&(W=f(c()),j[z]=W),W}function f(E){let P=[],F=[],z=[];for(let G=0;G<t;G++)P[G]=0,F[G]=0,z[G]=0;return{geometry:null,program:null,wireframe:!1,newAttributes:P,enabledAttributes:F,attributeDivisors:z,object:E,attributes:{},index:null}}function p(E,P,F,z){let G=s.attributes,j=P.attributes,W=0,ie=F.getAttributes();for(let V in ie)if(ie[V].location>=0){let he=G[V],Te=j[V];if(Te===void 0&&(V==="instanceMatrix"&&E.instanceMatrix&&(Te=E.instanceMatrix),V==="instanceColor"&&E.instanceColor&&(Te=E.instanceColor)),he===void 0||he.attribute!==Te||Te&&he.data!==Te.data)return!0;W++}return s.attributesNum!==W||s.index!==z}function _(E,P,F,z){let G={},j=P.attributes,W=0,ie=F.getAttributes();for(let V in ie)if(ie[V].location>=0){let he=j[V];he===void 0&&(V==="instanceMatrix"&&E.instanceMatrix&&(he=E.instanceMatrix),V==="instanceColor"&&E.instanceColor&&(he=E.instanceColor));let Te={};Te.attribute=he,he&&he.data&&(Te.data=he.data),G[V]=Te,W++}s.attributes=G,s.attributesNum=W,s.index=z}function g(){let E=s.newAttributes;for(let P=0,F=E.length;P<F;P++)E[P]=0}function m(E){h(E,0)}function h(E,P){let F=s.newAttributes,z=s.enabledAttributes,G=s.attributeDivisors;F[E]=1,z[E]===0&&(n.enableVertexAttribArray(E),z[E]=1),G[E]!==P&&(n.vertexAttribDivisor(E,P),G[E]=P)}function y(){let E=s.newAttributes,P=s.enabledAttributes;for(let F=0,z=P.length;F<z;F++)P[F]!==E[F]&&(n.disableVertexAttribArray(F),P[F]=0)}function x(E,P,F,z,G,j,W){W===!0?n.vertexAttribIPointer(E,P,F,G,j):n.vertexAttribPointer(E,P,F,z,G,j)}function v(E,P,F,z){g();let G=z.attributes,j=F.getAttributes(),W=P.defaultAttributeValues;for(let ie in j){let V=j[ie];if(V.location>=0){let ae=G[ie];if(ae===void 0&&(ie==="instanceMatrix"&&E.instanceMatrix&&(ae=E.instanceMatrix),ie==="instanceColor"&&E.instanceColor&&(ae=E.instanceColor)),ae!==void 0){let he=ae.normalized,Te=ae.itemSize,Ke=e.get(ae);if(Ke===void 0)continue;let yt=Ke.buffer,wt=Ke.type,at=Ke.bytesPerElement,q=wt===n.INT||wt===n.UNSIGNED_INT||ae.gpuType===hl;if(ae.isInterleavedBufferAttribute){let Z=ae.data,pe=Z.stride,Fe=ae.offset;if(Z.isInstancedInterleavedBuffer){for(let we=0;we<V.locationSize;we++)h(V.location+we,Z.meshPerAttribute);E.isInstancedMesh!==!0&&z._maxInstanceCount===void 0&&(z._maxInstanceCount=Z.meshPerAttribute*Z.count)}else for(let we=0;we<V.locationSize;we++)m(V.location+we);n.bindBuffer(n.ARRAY_BUFFER,yt);for(let we=0;we<V.locationSize;we++)x(V.location+we,Te/V.locationSize,wt,he,pe*at,(Fe+Te/V.locationSize*we)*at,q)}else{if(ae.isInstancedBufferAttribute){for(let Z=0;Z<V.locationSize;Z++)h(V.location+Z,ae.meshPerAttribute);E.isInstancedMesh!==!0&&z._maxInstanceCount===void 0&&(z._maxInstanceCount=ae.meshPerAttribute*ae.count)}else for(let Z=0;Z<V.locationSize;Z++)m(V.location+Z);n.bindBuffer(n.ARRAY_BUFFER,yt);for(let Z=0;Z<V.locationSize;Z++)x(V.location+Z,Te/V.locationSize,wt,he,Te*at,Te/V.locationSize*Z*at,q)}}else if(W!==void 0){let he=W[ie];if(he!==void 0)switch(he.length){case 2:n.vertexAttrib2fv(V.location,he);break;case 3:n.vertexAttrib3fv(V.location,he);break;case 4:n.vertexAttrib4fv(V.location,he);break;default:n.vertexAttrib1fv(V.location,he)}}}}y()}function w(){N();for(let E in i){let P=i[E];for(let F in P){let z=P[F];for(let G in z)u(z[G].object),delete z[G];delete P[F]}delete i[E]}}function A(E){if(i[E.id]===void 0)return;let P=i[E.id];for(let F in P){let z=P[F];for(let G in z)u(z[G].object),delete z[G];delete P[F]}delete i[E.id]}function C(E){for(let P in i){let F=i[P];if(F[E.id]===void 0)continue;let z=F[E.id];for(let G in z)u(z[G].object),delete z[G];delete F[E.id]}}function N(){S(),o=!0,s!==r&&(s=r,l(s.object))}function S(){r.geometry=null,r.program=null,r.wireframe=!1}return{setup:a,reset:N,resetDefaultState:S,dispose:w,releaseStatesOfGeometry:A,releaseStatesOfProgram:C,initAttributes:g,enableAttribute:m,disableUnusedAttributes:y}}function qM(n,e,t){let i;function r(l){i=l}function s(l,u){n.drawArrays(i,l,u),t.update(u,i,1)}function o(l,u,d){d!==0&&(n.drawArraysInstanced(i,l,u,d),t.update(u,i,d))}function a(l,u,d){if(d===0)return;e.get("WEBGL_multi_draw").multiDrawArraysWEBGL(i,l,0,u,0,d);let p=0;for(let _=0;_<d;_++)p+=u[_];t.update(p,i,1)}function c(l,u,d,f){if(d===0)return;let p=e.get("WEBGL_multi_draw");if(p===null)for(let _=0;_<l.length;_++)o(l[_],u[_],f[_]);else{p.multiDrawArraysInstancedWEBGL(i,l,0,u,0,f,0,d);let _=0;for(let g=0;g<d;g++)_+=u[g]*f[g];t.update(_,i,1)}}this.setMode=r,this.render=s,this.renderInstances=o,this.renderMultiDraw=a,this.renderMultiDrawInstances=c}function XM(n,e,t,i){let r;function s(){if(r!==void 0)return r;if(e.has("EXT_texture_filter_anisotropic")===!0){let C=e.get("EXT_texture_filter_anisotropic");r=n.getParameter(C.MAX_TEXTURE_MAX_ANISOTROPY_EXT)}else r=0;return r}function o(C){return!(C!==Vn&&i.convert(C)!==n.getParameter(n.IMPLEMENTATION_COLOR_READ_FORMAT))}function a(C){let N=C===Bs&&(e.has("EXT_color_buffer_half_float")||e.has("EXT_color_buffer_float"));return!(C!==gi&&i.convert(C)!==n.getParameter(n.IMPLEMENTATION_COLOR_READ_TYPE)&&C!==ti&&!N)}function c(C){if(C==="highp"){if(n.getShaderPrecisionFormat(n.VERTEX_SHADER,n.HIGH_FLOAT).precision>0&&n.getShaderPrecisionFormat(n.FRAGMENT_SHADER,n.HIGH_FLOAT).precision>0)return"highp";C="mediump"}return C==="mediump"&&n.getShaderPrecisionFormat(n.VERTEX_SHADER,n.MEDIUM_FLOAT).precision>0&&n.getShaderPrecisionFormat(n.FRAGMENT_SHADER,n.MEDIUM_FLOAT).precision>0?"mediump":"lowp"}let l=t.precision!==void 0?t.precision:"highp",u=c(l);u!==l&&(console.warn("THREE.WebGLRenderer:",l,"not supported, using",u,"instead."),l=u);let d=t.logarithmicDepthBuffer===!0,f=t.reversedDepthBuffer===!0&&e.has("EXT_clip_control"),p=n.getParameter(n.MAX_TEXTURE_IMAGE_UNITS),_=n.getParameter(n.MAX_VERTEX_TEXTURE_IMAGE_UNITS),g=n.getParameter(n.MAX_TEXTURE_SIZE),m=n.getParameter(n.MAX_CUBE_MAP_TEXTURE_SIZE),h=n.getParameter(n.MAX_VERTEX_ATTRIBS),y=n.getParameter(n.MAX_VERTEX_UNIFORM_VECTORS),x=n.getParameter(n.MAX_VARYING_VECTORS),v=n.getParameter(n.MAX_FRAGMENT_UNIFORM_VECTORS),w=_>0,A=n.getParameter(n.MAX_SAMPLES);return{isWebGL2:!0,getMaxAnisotropy:s,getMaxPrecision:c,textureFormatReadable:o,textureTypeReadable:a,precision:l,logarithmicDepthBuffer:d,reversedDepthBuffer:f,maxTextures:p,maxVertexTextures:_,maxTextureSize:g,maxCubemapSize:m,maxAttributes:h,maxVertexUniforms:y,maxVaryings:x,maxFragmentUniforms:v,vertexTextures:w,maxSamples:A}}function jM(n){let e=this,t=null,i=0,r=!1,s=!1,o=new Bn,a=new ze,c={value:null,needsUpdate:!1};this.uniform=c,this.numPlanes=0,this.numIntersection=0,this.init=function(d,f){let p=d.length!==0||f||i!==0||r;return r=f,i=d.length,p},this.beginShadows=function(){s=!0,u(null)},this.endShadows=function(){s=!1},this.setGlobalState=function(d,f){t=u(d,f,0)},this.setState=function(d,f,p){let _=d.clippingPlanes,g=d.clipIntersection,m=d.clipShadows,h=n.get(d);if(!r||_===null||_.length===0||s&&!m)s?u(null):l();else{let y=s?0:i,x=y*4,v=h.clippingState||null;c.value=v,v=u(_,f,x,p);for(let w=0;w!==x;++w)v[w]=t[w];h.clippingState=v,this.numIntersection=g?this.numPlanes:0,this.numPlanes+=y}};function l(){c.value!==t&&(c.value=t,c.needsUpdate=i>0),e.numPlanes=i,e.numIntersection=0}function u(d,f,p,_){let g=d!==null?d.length:0,m=null;if(g!==0){if(m=c.value,_!==!0||m===null){let h=p+g*4,y=f.matrixWorldInverse;a.getNormalMatrix(y),(m===null||m.length<h)&&(m=new Float32Array(h));for(let x=0,v=p;x!==g;++x,v+=4)o.copy(d[x]).applyMatrix4(y,a),o.normal.toArray(m,v),m[v+3]=o.constant}c.value=m,c.needsUpdate=!0}return e.numPlanes=g,e.numIntersection=0,m}}function YM(n){let e=new WeakMap;function t(o,a){return a===cl?o.mapping=Br:a===ll&&(o.mapping=zr),o}function i(o){if(o&&o.isTexture){let a=o.mapping;if(a===cl||a===ll)if(e.has(o)){let c=e.get(o).texture;return t(c,o.mapping)}else{let c=o.image;if(c&&c.height>0){let l=new Oc(c.height);return l.fromEquirectangularTexture(n,o),e.set(o,l),o.addEventListener("dispose",r),t(l.texture,o.mapping)}else return null}}return o}function r(o){let a=o.target;a.removeEventListener("dispose",r);let c=e.get(a);c!==void 0&&(e.delete(a),c.dispose())}function s(){e=new WeakMap}return{get:i,dispose:s}}var Hs=4,_g=[.125,.215,.35,.446,.526,.582],Wr=20,Qh=new Qc,yg=new Je,ed=null,td=0,nd=0,id=!1,Gr=(1+Math.sqrt(5))/2,$s=1/Gr,vg=[new D(-Gr,$s,0),new D(Gr,$s,0),new D(-$s,0,Gr),new D($s,0,Gr),new D(0,Gr,-$s),new D(0,Gr,$s),new D(-1,1,-1),new D(1,1,-1),new D(-1,1,1),new D(1,1,1)],ZM=new D,Yl=class{constructor(e){this._renderer=e,this._pingPongRenderTarget=null,this._lodMax=0,this._cubeSize=0,this._lodPlanes=[],this._sizeLods=[],this._sigmas=[],this._blurMaterial=null,this._cubemapMaterial=null,this._equirectMaterial=null,this._compileMaterial(this._blurMaterial)}fromScene(e,t=0,i=.1,r=100,s={}){let{size:o=256,position:a=ZM}=s;ed=this._renderer.getRenderTarget(),td=this._renderer.getActiveCubeFace(),nd=this._renderer.getActiveMipmapLevel(),id=this._renderer.xr.enabled,this._renderer.xr.enabled=!1,this._setSize(o);let c=this._allocateTargets();return c.depthBuffer=!0,this._sceneToCubeUV(e,i,r,c,a),t>0&&this._blur(c,0,0,t),this._applyPMREM(c),this._cleanup(c),c}fromEquirectangular(e,t=null){return this._fromTexture(e,t)}fromCubemap(e,t=null){return this._fromTexture(e,t)}compileCubemapShader(){this._cubemapMaterial===null&&(this._cubemapMaterial=Sg(),this._compileMaterial(this._cubemapMaterial))}compileEquirectangularShader(){this._equirectMaterial===null&&(this._equirectMaterial=bg(),this._compileMaterial(this._equirectMaterial))}dispose(){this._dispose(),this._cubemapMaterial!==null&&this._cubemapMaterial.dispose(),this._equirectMaterial!==null&&this._equirectMaterial.dispose()}_setSize(e){this._lodMax=Math.floor(Math.log2(e)),this._cubeSize=Math.pow(2,this._lodMax)}_dispose(){this._blurMaterial!==null&&this._blurMaterial.dispose(),this._pingPongRenderTarget!==null&&this._pingPongRenderTarget.dispose();for(let e=0;e<this._lodPlanes.length;e++)this._lodPlanes[e].dispose()}_cleanup(e){this._renderer.setRenderTarget(ed,td,nd),this._renderer.xr.enabled=id,e.scissorTest=!1,Xl(e,0,0,e.width,e.height)}_fromTexture(e,t){e.mapping===Br||e.mapping===zr?this._setSize(e.image.length===0?16:e.image[0].width||e.image[0].image.width):this._setSize(e.image.width/4),ed=this._renderer.getRenderTarget(),td=this._renderer.getActiveCubeFace(),nd=this._renderer.getActiveMipmapLevel(),id=this._renderer.xr.enabled,this._renderer.xr.enabled=!1;let i=t||this._allocateTargets();return this._textureToCubeUV(e,i),this._applyPMREM(i),this._cleanup(i),i}_allocateTargets(){let e=3*Math.max(this._cubeSize,112),t=4*this._cubeSize,i={magFilter:Qn,minFilter:Qn,generateMipmaps:!1,type:Bs,format:Vn,colorSpace:Ur,depthBuffer:!1},r=xg(e,t,i);if(this._pingPongRenderTarget===null||this._pingPongRenderTarget.width!==e||this._pingPongRenderTarget.height!==t){this._pingPongRenderTarget!==null&&this._dispose(),this._pingPongRenderTarget=xg(e,t,i);let{_lodMax:s}=this;({sizeLods:this._sizeLods,lodPlanes:this._lodPlanes,sigmas:this._sigmas}=KM(s)),this._blurMaterial=JM(s,e,t)}return r}_compileMaterial(e){let t=new qt(this._lodPlanes[0],e);this._renderer.compile(t,Qh)}_sceneToCubeUV(e,t,i,r,s){let c=new Gt(90,1,t,i),l=[1,-1,1,1,1,1],u=[1,1,1,-1,-1,-1],d=this._renderer,f=d.autoClear,p=d.toneMapping;d.getClearColor(yg),d.toneMapping=Fi,d.autoClear=!1,d.state.buffers.depth.getReversed()&&(d.setRenderTarget(r),d.clearDepth(),d.setRenderTarget(null));let g=new zn({name:"PMREM.Background",side:hn,depthWrite:!1,depthTest:!1}),m=new qt(new ir,g),h=!1,y=e.background;y?y.isColor&&(g.color.copy(y),e.background=null,h=!0):(g.color.copy(yg),h=!0);for(let x=0;x<6;x++){let v=x%3;v===0?(c.up.set(0,l[x],0),c.position.set(s.x,s.y,s.z),c.lookAt(s.x+u[x],s.y,s.z)):v===1?(c.up.set(0,0,l[x]),c.position.set(s.x,s.y,s.z),c.lookAt(s.x,s.y+u[x],s.z)):(c.up.set(0,l[x],0),c.position.set(s.x,s.y,s.z),c.lookAt(s.x,s.y,s.z+u[x]));let w=this._cubeSize;Xl(r,v*w,x>2?w:0,w,w),d.setRenderTarget(r),h&&d.render(m,c),d.render(e,c)}m.geometry.dispose(),m.material.dispose(),d.toneMapping=p,d.autoClear=f,e.background=y}_textureToCubeUV(e,t){let i=this._renderer,r=e.mapping===Br||e.mapping===zr;r?(this._cubemapMaterial===null&&(this._cubemapMaterial=Sg()),this._cubemapMaterial.uniforms.flipEnvMap.value=e.isRenderTargetTexture===!1?-1:1):this._equirectMaterial===null&&(this._equirectMaterial=bg());let s=r?this._cubemapMaterial:this._equirectMaterial,o=new qt(this._lodPlanes[0],s),a=s.uniforms;a.envMap.value=e;let c=this._cubeSize;Xl(t,0,0,3*c,2*c),i.setRenderTarget(t),i.render(o,Qh)}_applyPMREM(e){let t=this._renderer,i=t.autoClear;t.autoClear=!1;let r=this._lodPlanes.length;for(let s=1;s<r;s++){let o=Math.sqrt(this._sigmas[s]*this._sigmas[s]-this._sigmas[s-1]*this._sigmas[s-1]),a=vg[(r-s-1)%vg.length];this._blur(e,s-1,s,o,a)}t.autoClear=i}_blur(e,t,i,r,s){let o=this._pingPongRenderTarget;this._halfBlur(e,o,t,i,r,"latitudinal",s),this._halfBlur(o,e,i,i,r,"longitudinal",s)}_halfBlur(e,t,i,r,s,o,a){let c=this._renderer,l=this._blurMaterial;o!=="latitudinal"&&o!=="longitudinal"&&console.error("blur direction must be either latitudinal or longitudinal!");let u=3,d=new qt(this._lodPlanes[r],l),f=l.uniforms,p=this._sizeLods[i]-1,_=isFinite(s)?Math.PI/(2*p):2*Math.PI/(2*Wr-1),g=s/_,m=isFinite(s)?1+Math.floor(u*g):Wr;m>Wr&&console.warn(`sigmaRadians, ${s}, is too large and will clip, as it requested ${m} samples when the maximum is set to ${Wr}`);let h=[],y=0;for(let C=0;C<Wr;++C){let N=C/g,S=Math.exp(-N*N/2);h.push(S),C===0?y+=S:C<m&&(y+=2*S)}for(let C=0;C<h.length;C++)h[C]=h[C]/y;f.envMap.value=e.texture,f.samples.value=m,f.weights.value=h,f.latitudinal.value=o==="latitudinal",a&&(f.poleAxis.value=a);let{_lodMax:x}=this;f.dTheta.value=_,f.mipInt.value=x-i;let v=this._sizeLods[r],w=3*v*(r>x-Hs?r-x+Hs:0),A=4*(this._cubeSize-v);Xl(t,w,A,3*v,2*v),c.setRenderTarget(t),c.render(d,Qh)}};function KM(n){let e=[],t=[],i=[],r=n,s=n-Hs+1+_g.length;for(let o=0;o<s;o++){let a=Math.pow(2,r);t.push(a);let c=1/a;o>n-Hs?c=_g[o-n+Hs-1]:o===0&&(c=0),i.push(c);let l=1/(a-2),u=-l,d=1+l,f=[u,u,d,u,d,d,u,u,d,d,u,d],p=6,_=6,g=3,m=2,h=1,y=new Float32Array(g*_*p),x=new Float32Array(m*_*p),v=new Float32Array(h*_*p);for(let A=0;A<p;A++){let C=A%3*2/3-1,N=A>2?0:-1,S=[C,N,0,C+2/3,N,0,C+2/3,N+1,0,C,N,0,C+2/3,N+1,0,C,N+1,0];y.set(S,g*_*A),x.set(f,m*_*A);let E=[A,A,A,A,A,A];v.set(E,h*_*A)}let w=new Ft;w.setAttribute("position",new un(y,g)),w.setAttribute("uv",new un(x,m)),w.setAttribute("faceIndex",new un(v,h)),e.push(w),r>Hs&&r--}return{lodPlanes:e,sizeLods:t,sigmas:i}}function xg(n,e,t){let i=new ui(n,e,t);return i.texture.mapping=Qo,i.texture.name="PMREM.cubeUv",i.scissorTest=!0,i}function Xl(n,e,t,i,r){n.viewport.set(e,t,i,r),n.scissor.set(e,t,i,r)}function JM(n,e,t){let i=new Float32Array(Wr),r=new D(0,1,0);return new ei({name:"SphericalGaussianBlur",defines:{n:Wr,CUBEUV_TEXEL_WIDTH:1/e,CUBEUV_TEXEL_HEIGHT:1/t,CUBEUV_MAX_MIP:`${n}.0`},uniforms:{envMap:{value:null},samples:{value:1},weights:{value:i},latitudinal:{value:!1},dTheta:{value:0},mipInt:{value:0},poleAxis:{value:r}},vertexShader:fd(),fragmentShader:`

			precision mediump float;
			precision mediump int;

			varying vec3 vOutputDirection;

			uniform sampler2D envMap;
			uniform int samples;
			uniform float weights[ n ];
			uniform bool latitudinal;
			uniform float dTheta;
			uniform float mipInt;
			uniform vec3 poleAxis;

			#define ENVMAP_TYPE_CUBE_UV
			#include <cube_uv_reflection_fragment>

			vec3 getSample( float theta, vec3 axis ) {

				float cosTheta = cos( theta );
				// Rodrigues' axis-angle rotation
				vec3 sampleDirection = vOutputDirection * cosTheta
					+ cross( axis, vOutputDirection ) * sin( theta )
					+ axis * dot( axis, vOutputDirection ) * ( 1.0 - cosTheta );

				return bilinearCubeUV( envMap, sampleDirection, mipInt );

			}

			void main() {

				vec3 axis = latitudinal ? poleAxis : cross( poleAxis, vOutputDirection );

				if ( all( equal( axis, vec3( 0.0 ) ) ) ) {

					axis = vec3( vOutputDirection.z, 0.0, - vOutputDirection.x );

				}

				axis = normalize( axis );

				gl_FragColor = vec4( 0.0, 0.0, 0.0, 1.0 );
				gl_FragColor.rgb += weights[ 0 ] * getSample( 0.0, axis );

				for ( int i = 1; i < n; i++ ) {

					if ( i >= samples ) {

						break;

					}

					float theta = dTheta * float( i );
					gl_FragColor.rgb += weights[ i ] * getSample( -1.0 * theta, axis );
					gl_FragColor.rgb += weights[ i ] * getSample( theta, axis );

				}

			}
		`,blending:Oi,depthTest:!1,depthWrite:!1})}function bg(){return new ei({name:"EquirectangularToCubeUV",uniforms:{envMap:{value:null}},vertexShader:fd(),fragmentShader:`

			precision mediump float;
			precision mediump int;

			varying vec3 vOutputDirection;

			uniform sampler2D envMap;

			#include <common>

			void main() {

				vec3 outputDirection = normalize( vOutputDirection );
				vec2 uv = equirectUv( outputDirection );

				gl_FragColor = vec4( texture2D ( envMap, uv ).rgb, 1.0 );

			}
		`,blending:Oi,depthTest:!1,depthWrite:!1})}function Sg(){return new ei({name:"CubemapToCubeUV",uniforms:{envMap:{value:null},flipEnvMap:{value:-1}},vertexShader:fd(),fragmentShader:`

			precision mediump float;
			precision mediump int;

			uniform float flipEnvMap;

			varying vec3 vOutputDirection;

			uniform samplerCube envMap;

			void main() {

				gl_FragColor = textureCube( envMap, vec3( flipEnvMap * vOutputDirection.x, vOutputDirection.yz ) );

			}
		`,blending:Oi,depthTest:!1,depthWrite:!1})}function fd(){return`

		precision mediump float;
		precision mediump int;

		attribute float faceIndex;

		varying vec3 vOutputDirection;

		// RH coordinate system; PMREM face-indexing convention
		vec3 getDirection( vec2 uv, float face ) {

			uv = 2.0 * uv - 1.0;

			vec3 direction = vec3( uv, 1.0 );

			if ( face == 0.0 ) {

				direction = direction.zyx; // ( 1, v, u ) pos x

			} else if ( face == 1.0 ) {

				direction = direction.xzy;
				direction.xz *= -1.0; // ( -u, 1, -v ) pos y

			} else if ( face == 2.0 ) {

				direction.x *= -1.0; // ( -u, v, 1 ) pos z

			} else if ( face == 3.0 ) {

				direction = direction.zyx;
				direction.xz *= -1.0; // ( -1, v, -u ) neg x

			} else if ( face == 4.0 ) {

				direction = direction.xzy;
				direction.xy *= -1.0; // ( -u, -1, v ) neg y

			} else if ( face == 5.0 ) {

				direction.z *= -1.0; // ( u, v, -1 ) neg z

			}

			return direction;

		}

		void main() {

			vOutputDirection = getDirection( uv, faceIndex );
			gl_Position = vec4( position, 1.0 );

		}
	`}function QM(n){let e=new WeakMap,t=null;function i(a){if(a&&a.isTexture){let c=a.mapping,l=c===cl||c===ll,u=c===Br||c===zr;if(l||u){let d=e.get(a),f=d!==void 0?d.texture.pmremVersion:0;if(a.isRenderTargetTexture&&a.pmremVersion!==f)return t===null&&(t=new Yl(n)),d=l?t.fromEquirectangular(a,d):t.fromCubemap(a,d),d.texture.pmremVersion=a.pmremVersion,e.set(a,d),d.texture;if(d!==void 0)return d.texture;{let p=a.image;return l&&p&&p.height>0||u&&p&&r(p)?(t===null&&(t=new Yl(n)),d=l?t.fromEquirectangular(a):t.fromCubemap(a),d.texture.pmremVersion=a.pmremVersion,e.set(a,d),a.addEventListener("dispose",s),d.texture):null}}}return a}function r(a){let c=0,l=6;for(let u=0;u<l;u++)a[u]!==void 0&&c++;return c===l}function s(a){let c=a.target;c.removeEventListener("dispose",s);let l=e.get(c);l!==void 0&&(e.delete(c),l.dispose())}function o(){e=new WeakMap,t!==null&&(t.dispose(),t=null)}return{get:i,dispose:o}}function eE(n){let e={};function t(i){if(e[i]!==void 0)return e[i];let r;switch(i){case"WEBGL_depth_texture":r=n.getExtension("WEBGL_depth_texture")||n.getExtension("MOZ_WEBGL_depth_texture")||n.getExtension("WEBKIT_WEBGL_depth_texture");break;case"EXT_texture_filter_anisotropic":r=n.getExtension("EXT_texture_filter_anisotropic")||n.getExtension("MOZ_EXT_texture_filter_anisotropic")||n.getExtension("WEBKIT_EXT_texture_filter_anisotropic");break;case"WEBGL_compressed_texture_s3tc":r=n.getExtension("WEBGL_compressed_texture_s3tc")||n.getExtension("MOZ_WEBGL_compressed_texture_s3tc")||n.getExtension("WEBKIT_WEBGL_compressed_texture_s3tc");break;case"WEBGL_compressed_texture_pvrtc":r=n.getExtension("WEBGL_compressed_texture_pvrtc")||n.getExtension("WEBKIT_WEBGL_compressed_texture_pvrtc");break;default:r=n.getExtension(i)}return e[i]=r,r}return{has:function(i){return t(i)!==null},init:function(){t("EXT_color_buffer_float"),t("WEBGL_clip_cull_distance"),t("OES_texture_float_linear"),t("EXT_color_buffer_half_float"),t("WEBGL_multisampled_render_to_texture"),t("WEBGL_render_shared_exponent")},get:function(i){let r=t(i);return r===null&&Is("THREE.WebGLRenderer: "+i+" extension not supported."),r}}}function tE(n,e,t,i){let r={},s=new WeakMap;function o(d){let f=d.target;f.index!==null&&e.remove(f.index);for(let _ in f.attributes)e.remove(f.attributes[_]);f.removeEventListener("dispose",o),delete r[f.id];let p=s.get(f);p&&(e.remove(p),s.delete(f)),i.releaseStatesOfGeometry(f),f.isInstancedBufferGeometry===!0&&delete f._maxInstanceCount,t.memory.geometries--}function a(d,f){return r[f.id]===!0||(f.addEventListener("dispose",o),r[f.id]=!0,t.memory.geometries++),f}function c(d){let f=d.attributes;for(let p in f)e.update(f[p],n.ARRAY_BUFFER)}function l(d){let f=[],p=d.index,_=d.attributes.position,g=0;if(p!==null){let y=p.array;g=p.version;for(let x=0,v=y.length;x<v;x+=3){let w=y[x+0],A=y[x+1],C=y[x+2];f.push(w,A,A,C,C,w)}}else if(_!==void 0){let y=_.array;g=_.version;for(let x=0,v=y.length/3-1;x<v;x+=3){let w=x+0,A=x+1,C=x+2;f.push(w,A,A,C,C,w)}}else return;let m=new(jh(f)?Lo:No)(f,1);m.version=g;let h=s.get(d);h&&e.remove(h),s.set(d,m)}function u(d){let f=s.get(d);if(f){let p=d.index;p!==null&&f.version<p.version&&l(d)}else l(d);return s.get(d)}return{get:a,update:c,getWireframeAttribute:u}}function nE(n,e,t){let i;function r(f){i=f}let s,o;function a(f){s=f.type,o=f.bytesPerElement}function c(f,p){n.drawElements(i,p,s,f*o),t.update(p,i,1)}function l(f,p,_){_!==0&&(n.drawElementsInstanced(i,p,s,f*o,_),t.update(p,i,_))}function u(f,p,_){if(_===0)return;e.get("WEBGL_multi_draw").multiDrawElementsWEBGL(i,p,0,s,f,0,_);let m=0;for(let h=0;h<_;h++)m+=p[h];t.update(m,i,1)}function d(f,p,_,g){if(_===0)return;let m=e.get("WEBGL_multi_draw");if(m===null)for(let h=0;h<f.length;h++)l(f[h]/o,p[h],g[h]);else{m.multiDrawElementsInstancedWEBGL(i,p,0,s,f,0,g,0,_);let h=0;for(let y=0;y<_;y++)h+=p[y]*g[y];t.update(h,i,1)}}this.setMode=r,this.setIndex=a,this.render=c,this.renderInstances=l,this.renderMultiDraw=u,this.renderMultiDrawInstances=d}function iE(n){let e={geometries:0,textures:0},t={frame:0,calls:0,triangles:0,points:0,lines:0};function i(s,o,a){switch(t.calls++,o){case n.TRIANGLES:t.triangles+=a*(s/3);break;case n.LINES:t.lines+=a*(s/2);break;case n.LINE_STRIP:t.lines+=a*(s-1);break;case n.LINE_LOOP:t.lines+=a*s;break;case n.POINTS:t.points+=a*s;break;default:console.error("THREE.WebGLInfo: Unknown draw mode:",o);break}}function r(){t.calls=0,t.triangles=0,t.points=0,t.lines=0}return{memory:e,render:t,programs:null,autoReset:!0,reset:r,update:i}}function rE(n,e,t){let i=new WeakMap,r=new It;function s(o,a,c){let l=o.morphTargetInfluences,u=a.morphAttributes.position||a.morphAttributes.normal||a.morphAttributes.color,d=u!==void 0?u.length:0,f=i.get(a);if(f===void 0||f.count!==d){let S=function(){C.dispose(),i.delete(a),a.removeEventListener("dispose",S)};f!==void 0&&f.texture.dispose();let p=a.morphAttributes.position!==void 0,_=a.morphAttributes.normal!==void 0,g=a.morphAttributes.color!==void 0,m=a.morphAttributes.position||[],h=a.morphAttributes.normal||[],y=a.morphAttributes.color||[],x=0;p===!0&&(x=1),_===!0&&(x=2),g===!0&&(x=3);let v=a.attributes.position.count*x,w=1;v>e.maxTextureSize&&(w=Math.ceil(v/e.maxTextureSize),v=e.maxTextureSize);let A=new Float32Array(v*w*4*d),C=new Do(A,v,w,d);C.type=ti,C.needsUpdate=!0;let N=x*4;for(let E=0;E<d;E++){let P=m[E],F=h[E],z=y[E],G=v*w*4*E;for(let j=0;j<P.count;j++){let W=j*N;p===!0&&(r.fromBufferAttribute(P,j),A[G+W+0]=r.x,A[G+W+1]=r.y,A[G+W+2]=r.z,A[G+W+3]=0),_===!0&&(r.fromBufferAttribute(F,j),A[G+W+4]=r.x,A[G+W+5]=r.y,A[G+W+6]=r.z,A[G+W+7]=0),g===!0&&(r.fromBufferAttribute(z,j),A[G+W+8]=r.x,A[G+W+9]=r.y,A[G+W+10]=r.z,A[G+W+11]=z.itemSize===4?r.w:1)}}f={count:d,texture:C,size:new Re(v,w)},i.set(a,f),a.addEventListener("dispose",S)}if(o.isInstancedMesh===!0&&o.morphTexture!==null)c.getUniforms().setValue(n,"morphTexture",o.morphTexture,t);else{let p=0;for(let g=0;g<l.length;g++)p+=l[g];let _=a.morphTargetsRelative?1:1-p;c.getUniforms().setValue(n,"morphTargetBaseInfluence",_),c.getUniforms().setValue(n,"morphTargetInfluences",l)}c.getUniforms().setValue(n,"morphTargetsTexture",f.texture,t),c.getUniforms().setValue(n,"morphTargetsTextureSize",f.size)}return{update:s}}function sE(n,e,t,i){let r=new WeakMap;function s(c){let l=i.render.frame,u=c.geometry,d=e.get(c,u);if(r.get(d)!==l&&(e.update(d),r.set(d,l)),c.isInstancedMesh&&(c.hasEventListener("dispose",a)===!1&&c.addEventListener("dispose",a),r.get(c)!==l&&(t.update(c.instanceMatrix,n.ARRAY_BUFFER),c.instanceColor!==null&&t.update(c.instanceColor,n.ARRAY_BUFFER),r.set(c,l))),c.isSkinnedMesh){let f=c.skeleton;r.get(f)!==l&&(f.update(),r.set(f,l))}return d}function o(){r=new WeakMap}function a(c){let l=c.target;l.removeEventListener("dispose",a),t.remove(l.instanceMatrix),l.instanceColor!==null&&t.remove(l.instanceColor)}return{update:s,dispose:o}}var Vg=new vn,Mg=new Wo(1,1),$g=new Do,Hg=new Lc,Gg=new Oo,Eg=[],wg=[],Tg=new Float32Array(16),Ag=new Float32Array(9),Rg=new Float32Array(4);function Ws(n,e,t){let i=n[0];if(i<=0||i>0)return n;let r=e*t,s=Eg[r];if(s===void 0&&(s=new Float32Array(r),Eg[r]=s),e!==0){i.toArray(s,0);for(let o=1,a=0;o!==e;++o)a+=t,n[o].toArray(s,a)}return s}function kt(n,e){if(n.length!==e.length)return!1;for(let t=0,i=n.length;t<i;t++)if(n[t]!==e[t])return!1;return!0}function Bt(n,e){for(let t=0,i=e.length;t<i;t++)n[t]=e[t]}function Kl(n,e){let t=wg[e];t===void 0&&(t=new Int32Array(e),wg[e]=t);for(let i=0;i!==e;++i)t[i]=n.allocateTextureUnit();return t}function oE(n,e){let t=this.cache;t[0]!==e&&(n.uniform1f(this.addr,e),t[0]=e)}function aE(n,e){let t=this.cache;if(e.x!==void 0)(t[0]!==e.x||t[1]!==e.y)&&(n.uniform2f(this.addr,e.x,e.y),t[0]=e.x,t[1]=e.y);else{if(kt(t,e))return;n.uniform2fv(this.addr,e),Bt(t,e)}}function cE(n,e){let t=this.cache;if(e.x!==void 0)(t[0]!==e.x||t[1]!==e.y||t[2]!==e.z)&&(n.uniform3f(this.addr,e.x,e.y,e.z),t[0]=e.x,t[1]=e.y,t[2]=e.z);else if(e.r!==void 0)(t[0]!==e.r||t[1]!==e.g||t[2]!==e.b)&&(n.uniform3f(this.addr,e.r,e.g,e.b),t[0]=e.r,t[1]=e.g,t[2]=e.b);else{if(kt(t,e))return;n.uniform3fv(this.addr,e),Bt(t,e)}}function lE(n,e){let t=this.cache;if(e.x!==void 0)(t[0]!==e.x||t[1]!==e.y||t[2]!==e.z||t[3]!==e.w)&&(n.uniform4f(this.addr,e.x,e.y,e.z,e.w),t[0]=e.x,t[1]=e.y,t[2]=e.z,t[3]=e.w);else{if(kt(t,e))return;n.uniform4fv(this.addr,e),Bt(t,e)}}function uE(n,e){let t=this.cache,i=e.elements;if(i===void 0){if(kt(t,e))return;n.uniformMatrix2fv(this.addr,!1,e),Bt(t,e)}else{if(kt(t,i))return;Rg.set(i),n.uniformMatrix2fv(this.addr,!1,Rg),Bt(t,i)}}function hE(n,e){let t=this.cache,i=e.elements;if(i===void 0){if(kt(t,e))return;n.uniformMatrix3fv(this.addr,!1,e),Bt(t,e)}else{if(kt(t,i))return;Ag.set(i),n.uniformMatrix3fv(this.addr,!1,Ag),Bt(t,i)}}function dE(n,e){let t=this.cache,i=e.elements;if(i===void 0){if(kt(t,e))return;n.uniformMatrix4fv(this.addr,!1,e),Bt(t,e)}else{if(kt(t,i))return;Tg.set(i),n.uniformMatrix4fv(this.addr,!1,Tg),Bt(t,i)}}function fE(n,e){let t=this.cache;t[0]!==e&&(n.uniform1i(this.addr,e),t[0]=e)}function pE(n,e){let t=this.cache;if(e.x!==void 0)(t[0]!==e.x||t[1]!==e.y)&&(n.uniform2i(this.addr,e.x,e.y),t[0]=e.x,t[1]=e.y);else{if(kt(t,e))return;n.uniform2iv(this.addr,e),Bt(t,e)}}function mE(n,e){let t=this.cache;if(e.x!==void 0)(t[0]!==e.x||t[1]!==e.y||t[2]!==e.z)&&(n.uniform3i(this.addr,e.x,e.y,e.z),t[0]=e.x,t[1]=e.y,t[2]=e.z);else{if(kt(t,e))return;n.uniform3iv(this.addr,e),Bt(t,e)}}function gE(n,e){let t=this.cache;if(e.x!==void 0)(t[0]!==e.x||t[1]!==e.y||t[2]!==e.z||t[3]!==e.w)&&(n.uniform4i(this.addr,e.x,e.y,e.z,e.w),t[0]=e.x,t[1]=e.y,t[2]=e.z,t[3]=e.w);else{if(kt(t,e))return;n.uniform4iv(this.addr,e),Bt(t,e)}}function _E(n,e){let t=this.cache;t[0]!==e&&(n.uniform1ui(this.addr,e),t[0]=e)}function yE(n,e){let t=this.cache;if(e.x!==void 0)(t[0]!==e.x||t[1]!==e.y)&&(n.uniform2ui(this.addr,e.x,e.y),t[0]=e.x,t[1]=e.y);else{if(kt(t,e))return;n.uniform2uiv(this.addr,e),Bt(t,e)}}function vE(n,e){let t=this.cache;if(e.x!==void 0)(t[0]!==e.x||t[1]!==e.y||t[2]!==e.z)&&(n.uniform3ui(this.addr,e.x,e.y,e.z),t[0]=e.x,t[1]=e.y,t[2]=e.z);else{if(kt(t,e))return;n.uniform3uiv(this.addr,e),Bt(t,e)}}function xE(n,e){let t=this.cache;if(e.x!==void 0)(t[0]!==e.x||t[1]!==e.y||t[2]!==e.z||t[3]!==e.w)&&(n.uniform4ui(this.addr,e.x,e.y,e.z,e.w),t[0]=e.x,t[1]=e.y,t[2]=e.z,t[3]=e.w);else{if(kt(t,e))return;n.uniform4uiv(this.addr,e),Bt(t,e)}}function bE(n,e,t){let i=this.cache,r=t.allocateTextureUnit();i[0]!==r&&(n.uniform1i(this.addr,r),i[0]=r);let s;this.type===n.SAMPLER_2D_SHADOW?(Mg.compareFunction=Wh,s=Mg):s=Vg,t.setTexture2D(e||s,r)}function SE(n,e,t){let i=this.cache,r=t.allocateTextureUnit();i[0]!==r&&(n.uniform1i(this.addr,r),i[0]=r),t.setTexture3D(e||Hg,r)}function ME(n,e,t){let i=this.cache,r=t.allocateTextureUnit();i[0]!==r&&(n.uniform1i(this.addr,r),i[0]=r),t.setTextureCube(e||Gg,r)}function EE(n,e,t){let i=this.cache,r=t.allocateTextureUnit();i[0]!==r&&(n.uniform1i(this.addr,r),i[0]=r),t.setTexture2DArray(e||$g,r)}function wE(n){switch(n){case 5126:return oE;case 35664:return aE;case 35665:return cE;case 35666:return lE;case 35674:return uE;case 35675:return hE;case 35676:return dE;case 5124:case 35670:return fE;case 35667:case 35671:return pE;case 35668:case 35672:return mE;case 35669:case 35673:return gE;case 5125:return _E;case 36294:return yE;case 36295:return vE;case 36296:return xE;case 35678:case 36198:case 36298:case 36306:case 35682:return bE;case 35679:case 36299:case 36307:return SE;case 35680:case 36300:case 36308:case 36293:return ME;case 36289:case 36303:case 36311:case 36292:return EE}}function TE(n,e){n.uniform1fv(this.addr,e)}function AE(n,e){let t=Ws(e,this.size,2);n.uniform2fv(this.addr,t)}function RE(n,e){let t=Ws(e,this.size,3);n.uniform3fv(this.addr,t)}function CE(n,e){let t=Ws(e,this.size,4);n.uniform4fv(this.addr,t)}function PE(n,e){let t=Ws(e,this.size,4);n.uniformMatrix2fv(this.addr,!1,t)}function IE(n,e){let t=Ws(e,this.size,9);n.uniformMatrix3fv(this.addr,!1,t)}function DE(n,e){let t=Ws(e,this.size,16);n.uniformMatrix4fv(this.addr,!1,t)}function NE(n,e){n.uniform1iv(this.addr,e)}function LE(n,e){n.uniform2iv(this.addr,e)}function UE(n,e){n.uniform3iv(this.addr,e)}function OE(n,e){n.uniform4iv(this.addr,e)}function FE(n,e){n.uniform1uiv(this.addr,e)}function kE(n,e){n.uniform2uiv(this.addr,e)}function BE(n,e){n.uniform3uiv(this.addr,e)}function zE(n,e){n.uniform4uiv(this.addr,e)}function VE(n,e,t){let i=this.cache,r=e.length,s=Kl(t,r);kt(i,s)||(n.uniform1iv(this.addr,s),Bt(i,s));for(let o=0;o!==r;++o)t.setTexture2D(e[o]||Vg,s[o])}function $E(n,e,t){let i=this.cache,r=e.length,s=Kl(t,r);kt(i,s)||(n.uniform1iv(this.addr,s),Bt(i,s));for(let o=0;o!==r;++o)t.setTexture3D(e[o]||Hg,s[o])}function HE(n,e,t){let i=this.cache,r=e.length,s=Kl(t,r);kt(i,s)||(n.uniform1iv(this.addr,s),Bt(i,s));for(let o=0;o!==r;++o)t.setTextureCube(e[o]||Gg,s[o])}function GE(n,e,t){let i=this.cache,r=e.length,s=Kl(t,r);kt(i,s)||(n.uniform1iv(this.addr,s),Bt(i,s));for(let o=0;o!==r;++o)t.setTexture2DArray(e[o]||$g,s[o])}function WE(n){switch(n){case 5126:return TE;case 35664:return AE;case 35665:return RE;case 35666:return CE;case 35674:return PE;case 35675:return IE;case 35676:return DE;case 5124:case 35670:return NE;case 35667:case 35671:return LE;case 35668:case 35672:return UE;case 35669:case 35673:return OE;case 5125:return FE;case 36294:return kE;case 36295:return BE;case 36296:return zE;case 35678:case 36198:case 36298:case 36306:case 35682:return VE;case 35679:case 36299:case 36307:return $E;case 35680:case 36300:case 36308:case 36293:return HE;case 36289:case 36303:case 36311:case 36292:return GE}}var sd=class{constructor(e,t,i){this.id=e,this.addr=i,this.cache=[],this.type=t.type,this.setValue=wE(t.type)}},od=class{constructor(e,t,i){this.id=e,this.addr=i,this.cache=[],this.type=t.type,this.size=t.size,this.setValue=WE(t.type)}},ad=class{constructor(e){this.id=e,this.seq=[],this.map={}}setValue(e,t,i){let r=this.seq;for(let s=0,o=r.length;s!==o;++s){let a=r[s];a.setValue(e,t[a.id],i)}}},rd=/(\w+)(\])?(\[|\.)?/g;function Cg(n,e){n.seq.push(e),n.map[e.id]=e}function qE(n,e,t){let i=n.name,r=i.length;for(rd.lastIndex=0;;){let s=rd.exec(i),o=rd.lastIndex,a=s[1],c=s[2]==="]",l=s[3];if(c&&(a=a|0),l===void 0||l==="["&&o+2===r){Cg(t,l===void 0?new sd(a,n,e):new od(a,n,e));break}else{let d=t.map[a];d===void 0&&(d=new ad(a),Cg(t,d)),t=d}}}var Gs=class{constructor(e,t){this.seq=[],this.map={};let i=e.getProgramParameter(t,e.ACTIVE_UNIFORMS);for(let r=0;r<i;++r){let s=e.getActiveUniform(t,r),o=e.getUniformLocation(t,s.name);qE(s,o,this)}}setValue(e,t,i,r){let s=this.map[t];s!==void 0&&s.setValue(e,i,r)}setOptional(e,t,i){let r=t[i];r!==void 0&&this.setValue(e,i,r)}static upload(e,t,i,r){for(let s=0,o=t.length;s!==o;++s){let a=t[s],c=i[a.id];c.needsUpdate!==!1&&a.setValue(e,c.value,r)}}static seqWithValue(e,t){let i=[];for(let r=0,s=e.length;r!==s;++r){let o=e[r];o.id in t&&i.push(o)}return i}};function Pg(n,e,t){let i=n.createShader(e);return n.shaderSource(i,t),n.compileShader(i),i}var XE=37297,jE=0;function YE(n,e){let t=n.split(`
`),i=[],r=Math.max(e-6,0),s=Math.min(e+6,t.length);for(let o=r;o<s;o++){let a=o+1;i.push(`${a===e?">":" "} ${a}: ${t[o]}`)}return i.join(`
`)}var Ig=new ze;function ZE(n){rt._getMatrix(Ig,rt.workingColorSpace,n);let e=`mat3( ${Ig.elements.map(t=>t.toFixed(4))} )`;switch(rt.getTransfer(n)){case Co:return[e,"LinearTransferOETF"];case ht:return[e,"sRGBTransferOETF"];default:return console.warn("THREE.WebGLProgram: Unsupported color space: ",n),[e,"LinearTransferOETF"]}}function Dg(n,e,t){let i=n.getShaderParameter(e,n.COMPILE_STATUS),s=(n.getShaderInfoLog(e)||"").trim();if(i&&s==="")return"";let o=/ERROR: 0:(\d+)/.exec(s);if(o){let a=parseInt(o[1]);return t.toUpperCase()+`

`+s+`

`+YE(n.getShaderSource(e),a)}else return s}function KE(n,e){let t=ZE(e);return[`vec4 ${n}( vec4 value ) {`,`	return ${t[1]}( vec4( value.rgb * ${t[0]}, value.a ) );`,"}"].join(`
`)}function JE(n,e){let t;switch(e){case qm:t="Linear";break;case Xm:t="Reinhard";break;case jm:t="Cineon";break;case Ym:t="ACESFilmic";break;case Km:t="AgX";break;case Jm:t="Neutral";break;case Zm:t="Custom";break;default:console.warn("THREE.WebGLProgram: Unsupported toneMapping:",e),t="Linear"}return"vec3 "+n+"( vec3 color ) { return "+t+"ToneMapping( color ); }"}var jl=new D;function QE(){rt.getLuminanceCoefficients(jl);let n=jl.x.toFixed(4),e=jl.y.toFixed(4),t=jl.z.toFixed(4);return["float luminance( const in vec3 rgb ) {",`	const vec3 weights = vec3( ${n}, ${e}, ${t} );`,"	return dot( weights, rgb );","}"].join(`
`)}function ew(n){return[n.extensionClipCullDistance?"#extension GL_ANGLE_clip_cull_distance : require":"",n.extensionMultiDraw?"#extension GL_ANGLE_multi_draw : require":""].filter(oa).join(`
`)}function tw(n){let e=[];for(let t in n){let i=n[t];i!==!1&&e.push("#define "+t+" "+i)}return e.join(`
`)}function nw(n,e){let t={},i=n.getProgramParameter(e,n.ACTIVE_ATTRIBUTES);for(let r=0;r<i;r++){let s=n.getActiveAttrib(e,r),o=s.name,a=1;s.type===n.FLOAT_MAT2&&(a=2),s.type===n.FLOAT_MAT3&&(a=3),s.type===n.FLOAT_MAT4&&(a=4),t[o]={type:s.type,location:n.getAttribLocation(e,o),locationSize:a}}return t}function oa(n){return n!==""}function Ng(n,e){let t=e.numSpotLightShadows+e.numSpotLightMaps-e.numSpotLightShadowsWithMaps;return n.replace(/NUM_DIR_LIGHTS/g,e.numDirLights).replace(/NUM_SPOT_LIGHTS/g,e.numSpotLights).replace(/NUM_SPOT_LIGHT_MAPS/g,e.numSpotLightMaps).replace(/NUM_SPOT_LIGHT_COORDS/g,t).replace(/NUM_RECT_AREA_LIGHTS/g,e.numRectAreaLights).replace(/NUM_POINT_LIGHTS/g,e.numPointLights).replace(/NUM_HEMI_LIGHTS/g,e.numHemiLights).replace(/NUM_DIR_LIGHT_SHADOWS/g,e.numDirLightShadows).replace(/NUM_SPOT_LIGHT_SHADOWS_WITH_MAPS/g,e.numSpotLightShadowsWithMaps).replace(/NUM_SPOT_LIGHT_SHADOWS/g,e.numSpotLightShadows).replace(/NUM_POINT_LIGHT_SHADOWS/g,e.numPointLightShadows)}function Lg(n,e){return n.replace(/NUM_CLIPPING_PLANES/g,e.numClippingPlanes).replace(/UNION_CLIPPING_PLANES/g,e.numClippingPlanes-e.numClipIntersection)}var iw=/^[ \t]*#include +<([\w\d./]+)>/gm;function cd(n){return n.replace(iw,sw)}var rw=new Map;function sw(n,e){let t=We[e];if(t===void 0){let i=rw.get(e);if(i!==void 0)t=We[i],console.warn('THREE.WebGLRenderer: Shader chunk "%s" has been deprecated. Use "%s" instead.',e,i);else throw new Error("Can not resolve #include <"+e+">")}return cd(t)}var ow=/#pragma unroll_loop_start\s+for\s*\(\s*int\s+i\s*=\s*(\d+)\s*;\s*i\s*<\s*(\d+)\s*;\s*i\s*\+\+\s*\)\s*{([\s\S]+?)}\s+#pragma unroll_loop_end/g;function Ug(n){return n.replace(ow,aw)}function aw(n,e,t,i){let r="";for(let s=parseInt(e);s<parseInt(t);s++)r+=i.replace(/\[\s*i\s*\]/g,"[ "+s+" ]").replace(/UNROLLED_LOOP_INDEX/g,s);return r}function Og(n){let e=`precision ${n.precision} float;
	precision ${n.precision} int;
	precision ${n.precision} sampler2D;
	precision ${n.precision} samplerCube;
	precision ${n.precision} sampler3D;
	precision ${n.precision} sampler2DArray;
	precision ${n.precision} sampler2DShadow;
	precision ${n.precision} samplerCubeShadow;
	precision ${n.precision} sampler2DArrayShadow;
	precision ${n.precision} isampler2D;
	precision ${n.precision} isampler3D;
	precision ${n.precision} isamplerCube;
	precision ${n.precision} isampler2DArray;
	precision ${n.precision} usampler2D;
	precision ${n.precision} usampler3D;
	precision ${n.precision} usamplerCube;
	precision ${n.precision} usampler2DArray;
	`;return n.precision==="highp"?e+=`
#define HIGH_PRECISION`:n.precision==="mediump"?e+=`
#define MEDIUM_PRECISION`:n.precision==="lowp"&&(e+=`
#define LOW_PRECISION`),e}function cw(n){let e="SHADOWMAP_TYPE_BASIC";return n.shadowMapType===Dh?e="SHADOWMAP_TYPE_PCF":n.shadowMapType===wm?e="SHADOWMAP_TYPE_PCF_SOFT":n.shadowMapType===mi&&(e="SHADOWMAP_TYPE_VSM"),e}function lw(n){let e="ENVMAP_TYPE_CUBE";if(n.envMap)switch(n.envMapMode){case Br:case zr:e="ENVMAP_TYPE_CUBE";break;case Qo:e="ENVMAP_TYPE_CUBE_UV";break}return e}function uw(n){let e="ENVMAP_MODE_REFLECTION";if(n.envMap)switch(n.envMapMode){case zr:e="ENVMAP_MODE_REFRACTION";break}return e}function hw(n){let e="ENVMAP_BLENDING_NONE";if(n.envMap)switch(n.combine){case Oh:e="ENVMAP_BLENDING_MULTIPLY";break;case Gm:e="ENVMAP_BLENDING_MIX";break;case Wm:e="ENVMAP_BLENDING_ADD";break}return e}function dw(n){let e=n.envMapCubeUVHeight;if(e===null)return null;let t=Math.log2(e)-2,i=1/e;return{texelWidth:1/(3*Math.max(Math.pow(2,t),112)),texelHeight:i,maxMip:t}}function fw(n,e,t,i){let r=n.getContext(),s=t.defines,o=t.vertexShader,a=t.fragmentShader,c=cw(t),l=lw(t),u=uw(t),d=hw(t),f=dw(t),p=ew(t),_=tw(s),g=r.createProgram(),m,h,y=t.glslVersion?"#version "+t.glslVersion+`
`:"";t.isRawShaderMaterial?(m=["#define SHADER_TYPE "+t.shaderType,"#define SHADER_NAME "+t.shaderName,_].filter(oa).join(`
`),m.length>0&&(m+=`
`),h=["#define SHADER_TYPE "+t.shaderType,"#define SHADER_NAME "+t.shaderName,_].filter(oa).join(`
`),h.length>0&&(h+=`
`)):(m=[Og(t),"#define SHADER_TYPE "+t.shaderType,"#define SHADER_NAME "+t.shaderName,_,t.extensionClipCullDistance?"#define USE_CLIP_DISTANCE":"",t.batching?"#define USE_BATCHING":"",t.batchingColor?"#define USE_BATCHING_COLOR":"",t.instancing?"#define USE_INSTANCING":"",t.instancingColor?"#define USE_INSTANCING_COLOR":"",t.instancingMorph?"#define USE_INSTANCING_MORPH":"",t.useFog&&t.fog?"#define USE_FOG":"",t.useFog&&t.fogExp2?"#define FOG_EXP2":"",t.map?"#define USE_MAP":"",t.envMap?"#define USE_ENVMAP":"",t.envMap?"#define "+u:"",t.lightMap?"#define USE_LIGHTMAP":"",t.aoMap?"#define USE_AOMAP":"",t.bumpMap?"#define USE_BUMPMAP":"",t.normalMap?"#define USE_NORMALMAP":"",t.normalMapObjectSpace?"#define USE_NORMALMAP_OBJECTSPACE":"",t.normalMapTangentSpace?"#define USE_NORMALMAP_TANGENTSPACE":"",t.displacementMap?"#define USE_DISPLACEMENTMAP":"",t.emissiveMap?"#define USE_EMISSIVEMAP":"",t.anisotropy?"#define USE_ANISOTROPY":"",t.anisotropyMap?"#define USE_ANISOTROPYMAP":"",t.clearcoatMap?"#define USE_CLEARCOATMAP":"",t.clearcoatRoughnessMap?"#define USE_CLEARCOAT_ROUGHNESSMAP":"",t.clearcoatNormalMap?"#define USE_CLEARCOAT_NORMALMAP":"",t.iridescenceMap?"#define USE_IRIDESCENCEMAP":"",t.iridescenceThicknessMap?"#define USE_IRIDESCENCE_THICKNESSMAP":"",t.specularMap?"#define USE_SPECULARMAP":"",t.specularColorMap?"#define USE_SPECULAR_COLORMAP":"",t.specularIntensityMap?"#define USE_SPECULAR_INTENSITYMAP":"",t.roughnessMap?"#define USE_ROUGHNESSMAP":"",t.metalnessMap?"#define USE_METALNESSMAP":"",t.alphaMap?"#define USE_ALPHAMAP":"",t.alphaHash?"#define USE_ALPHAHASH":"",t.transmission?"#define USE_TRANSMISSION":"",t.transmissionMap?"#define USE_TRANSMISSIONMAP":"",t.thicknessMap?"#define USE_THICKNESSMAP":"",t.sheenColorMap?"#define USE_SHEEN_COLORMAP":"",t.sheenRoughnessMap?"#define USE_SHEEN_ROUGHNESSMAP":"",t.mapUv?"#define MAP_UV "+t.mapUv:"",t.alphaMapUv?"#define ALPHAMAP_UV "+t.alphaMapUv:"",t.lightMapUv?"#define LIGHTMAP_UV "+t.lightMapUv:"",t.aoMapUv?"#define AOMAP_UV "+t.aoMapUv:"",t.emissiveMapUv?"#define EMISSIVEMAP_UV "+t.emissiveMapUv:"",t.bumpMapUv?"#define BUMPMAP_UV "+t.bumpMapUv:"",t.normalMapUv?"#define NORMALMAP_UV "+t.normalMapUv:"",t.displacementMapUv?"#define DISPLACEMENTMAP_UV "+t.displacementMapUv:"",t.metalnessMapUv?"#define METALNESSMAP_UV "+t.metalnessMapUv:"",t.roughnessMapUv?"#define ROUGHNESSMAP_UV "+t.roughnessMapUv:"",t.anisotropyMapUv?"#define ANISOTROPYMAP_UV "+t.anisotropyMapUv:"",t.clearcoatMapUv?"#define CLEARCOATMAP_UV "+t.clearcoatMapUv:"",t.clearcoatNormalMapUv?"#define CLEARCOAT_NORMALMAP_UV "+t.clearcoatNormalMapUv:"",t.clearcoatRoughnessMapUv?"#define CLEARCOAT_ROUGHNESSMAP_UV "+t.clearcoatRoughnessMapUv:"",t.iridescenceMapUv?"#define IRIDESCENCEMAP_UV "+t.iridescenceMapUv:"",t.iridescenceThicknessMapUv?"#define IRIDESCENCE_THICKNESSMAP_UV "+t.iridescenceThicknessMapUv:"",t.sheenColorMapUv?"#define SHEEN_COLORMAP_UV "+t.sheenColorMapUv:"",t.sheenRoughnessMapUv?"#define SHEEN_ROUGHNESSMAP_UV "+t.sheenRoughnessMapUv:"",t.specularMapUv?"#define SPECULARMAP_UV "+t.specularMapUv:"",t.specularColorMapUv?"#define SPECULAR_COLORMAP_UV "+t.specularColorMapUv:"",t.specularIntensityMapUv?"#define SPECULAR_INTENSITYMAP_UV "+t.specularIntensityMapUv:"",t.transmissionMapUv?"#define TRANSMISSIONMAP_UV "+t.transmissionMapUv:"",t.thicknessMapUv?"#define THICKNESSMAP_UV "+t.thicknessMapUv:"",t.vertexTangents&&t.flatShading===!1?"#define USE_TANGENT":"",t.vertexColors?"#define USE_COLOR":"",t.vertexAlphas?"#define USE_COLOR_ALPHA":"",t.vertexUv1s?"#define USE_UV1":"",t.vertexUv2s?"#define USE_UV2":"",t.vertexUv3s?"#define USE_UV3":"",t.pointsUvs?"#define USE_POINTS_UV":"",t.flatShading?"#define FLAT_SHADED":"",t.skinning?"#define USE_SKINNING":"",t.morphTargets?"#define USE_MORPHTARGETS":"",t.morphNormals&&t.flatShading===!1?"#define USE_MORPHNORMALS":"",t.morphColors?"#define USE_MORPHCOLORS":"",t.morphTargetsCount>0?"#define MORPHTARGETS_TEXTURE_STRIDE "+t.morphTextureStride:"",t.morphTargetsCount>0?"#define MORPHTARGETS_COUNT "+t.morphTargetsCount:"",t.doubleSided?"#define DOUBLE_SIDED":"",t.flipSided?"#define FLIP_SIDED":"",t.shadowMapEnabled?"#define USE_SHADOWMAP":"",t.shadowMapEnabled?"#define "+c:"",t.sizeAttenuation?"#define USE_SIZEATTENUATION":"",t.numLightProbes>0?"#define USE_LIGHT_PROBES":"",t.logarithmicDepthBuffer?"#define USE_LOGARITHMIC_DEPTH_BUFFER":"",t.reversedDepthBuffer?"#define USE_REVERSED_DEPTH_BUFFER":"","uniform mat4 modelMatrix;","uniform mat4 modelViewMatrix;","uniform mat4 projectionMatrix;","uniform mat4 viewMatrix;","uniform mat3 normalMatrix;","uniform vec3 cameraPosition;","uniform bool isOrthographic;","#ifdef USE_INSTANCING","	attribute mat4 instanceMatrix;","#endif","#ifdef USE_INSTANCING_COLOR","	attribute vec3 instanceColor;","#endif","#ifdef USE_INSTANCING_MORPH","	uniform sampler2D morphTexture;","#endif","attribute vec3 position;","attribute vec3 normal;","attribute vec2 uv;","#ifdef USE_UV1","	attribute vec2 uv1;","#endif","#ifdef USE_UV2","	attribute vec2 uv2;","#endif","#ifdef USE_UV3","	attribute vec2 uv3;","#endif","#ifdef USE_TANGENT","	attribute vec4 tangent;","#endif","#if defined( USE_COLOR_ALPHA )","	attribute vec4 color;","#elif defined( USE_COLOR )","	attribute vec3 color;","#endif","#ifdef USE_SKINNING","	attribute vec4 skinIndex;","	attribute vec4 skinWeight;","#endif",`
`].filter(oa).join(`
`),h=[Og(t),"#define SHADER_TYPE "+t.shaderType,"#define SHADER_NAME "+t.shaderName,_,t.useFog&&t.fog?"#define USE_FOG":"",t.useFog&&t.fogExp2?"#define FOG_EXP2":"",t.alphaToCoverage?"#define ALPHA_TO_COVERAGE":"",t.map?"#define USE_MAP":"",t.matcap?"#define USE_MATCAP":"",t.envMap?"#define USE_ENVMAP":"",t.envMap?"#define "+l:"",t.envMap?"#define "+u:"",t.envMap?"#define "+d:"",f?"#define CUBEUV_TEXEL_WIDTH "+f.texelWidth:"",f?"#define CUBEUV_TEXEL_HEIGHT "+f.texelHeight:"",f?"#define CUBEUV_MAX_MIP "+f.maxMip+".0":"",t.lightMap?"#define USE_LIGHTMAP":"",t.aoMap?"#define USE_AOMAP":"",t.bumpMap?"#define USE_BUMPMAP":"",t.normalMap?"#define USE_NORMALMAP":"",t.normalMapObjectSpace?"#define USE_NORMALMAP_OBJECTSPACE":"",t.normalMapTangentSpace?"#define USE_NORMALMAP_TANGENTSPACE":"",t.emissiveMap?"#define USE_EMISSIVEMAP":"",t.anisotropy?"#define USE_ANISOTROPY":"",t.anisotropyMap?"#define USE_ANISOTROPYMAP":"",t.clearcoat?"#define USE_CLEARCOAT":"",t.clearcoatMap?"#define USE_CLEARCOATMAP":"",t.clearcoatRoughnessMap?"#define USE_CLEARCOAT_ROUGHNESSMAP":"",t.clearcoatNormalMap?"#define USE_CLEARCOAT_NORMALMAP":"",t.dispersion?"#define USE_DISPERSION":"",t.iridescence?"#define USE_IRIDESCENCE":"",t.iridescenceMap?"#define USE_IRIDESCENCEMAP":"",t.iridescenceThicknessMap?"#define USE_IRIDESCENCE_THICKNESSMAP":"",t.specularMap?"#define USE_SPECULARMAP":"",t.specularColorMap?"#define USE_SPECULAR_COLORMAP":"",t.specularIntensityMap?"#define USE_SPECULAR_INTENSITYMAP":"",t.roughnessMap?"#define USE_ROUGHNESSMAP":"",t.metalnessMap?"#define USE_METALNESSMAP":"",t.alphaMap?"#define USE_ALPHAMAP":"",t.alphaTest?"#define USE_ALPHATEST":"",t.alphaHash?"#define USE_ALPHAHASH":"",t.sheen?"#define USE_SHEEN":"",t.sheenColorMap?"#define USE_SHEEN_COLORMAP":"",t.sheenRoughnessMap?"#define USE_SHEEN_ROUGHNESSMAP":"",t.transmission?"#define USE_TRANSMISSION":"",t.transmissionMap?"#define USE_TRANSMISSIONMAP":"",t.thicknessMap?"#define USE_THICKNESSMAP":"",t.vertexTangents&&t.flatShading===!1?"#define USE_TANGENT":"",t.vertexColors||t.instancingColor||t.batchingColor?"#define USE_COLOR":"",t.vertexAlphas?"#define USE_COLOR_ALPHA":"",t.vertexUv1s?"#define USE_UV1":"",t.vertexUv2s?"#define USE_UV2":"",t.vertexUv3s?"#define USE_UV3":"",t.pointsUvs?"#define USE_POINTS_UV":"",t.gradientMap?"#define USE_GRADIENTMAP":"",t.flatShading?"#define FLAT_SHADED":"",t.doubleSided?"#define DOUBLE_SIDED":"",t.flipSided?"#define FLIP_SIDED":"",t.shadowMapEnabled?"#define USE_SHADOWMAP":"",t.shadowMapEnabled?"#define "+c:"",t.premultipliedAlpha?"#define PREMULTIPLIED_ALPHA":"",t.numLightProbes>0?"#define USE_LIGHT_PROBES":"",t.decodeVideoTexture?"#define DECODE_VIDEO_TEXTURE":"",t.decodeVideoTextureEmissive?"#define DECODE_VIDEO_TEXTURE_EMISSIVE":"",t.logarithmicDepthBuffer?"#define USE_LOGARITHMIC_DEPTH_BUFFER":"",t.reversedDepthBuffer?"#define USE_REVERSED_DEPTH_BUFFER":"","uniform mat4 viewMatrix;","uniform vec3 cameraPosition;","uniform bool isOrthographic;",t.toneMapping!==Fi?"#define TONE_MAPPING":"",t.toneMapping!==Fi?We.tonemapping_pars_fragment:"",t.toneMapping!==Fi?JE("toneMapping",t.toneMapping):"",t.dithering?"#define DITHERING":"",t.opaque?"#define OPAQUE":"",We.colorspace_pars_fragment,KE("linearToOutputTexel",t.outputColorSpace),QE(),t.useDepthPacking?"#define DEPTH_PACKING "+t.depthPacking:"",`
`].filter(oa).join(`
`)),o=cd(o),o=Ng(o,t),o=Lg(o,t),a=cd(a),a=Ng(a,t),a=Lg(a,t),o=Ug(o),a=Ug(a),t.isRawShaderMaterial!==!0&&(y=`#version 300 es
`,m=[p,"#define attribute in","#define varying out","#define texture2D texture"].join(`
`)+`
`+m,h=["#define varying in",t.glslVersion===qh?"":"layout(location = 0) out highp vec4 pc_fragColor;",t.glslVersion===qh?"":"#define gl_FragColor pc_fragColor","#define gl_FragDepthEXT gl_FragDepth","#define texture2D texture","#define textureCube texture","#define texture2DProj textureProj","#define texture2DLodEXT textureLod","#define texture2DProjLodEXT textureProjLod","#define textureCubeLodEXT textureLod","#define texture2DGradEXT textureGrad","#define texture2DProjGradEXT textureProjGrad","#define textureCubeGradEXT textureGrad"].join(`
`)+`
`+h);let x=y+m+o,v=y+h+a,w=Pg(r,r.VERTEX_SHADER,x),A=Pg(r,r.FRAGMENT_SHADER,v);r.attachShader(g,w),r.attachShader(g,A),t.index0AttributeName!==void 0?r.bindAttribLocation(g,0,t.index0AttributeName):t.morphTargets===!0&&r.bindAttribLocation(g,0,"position"),r.linkProgram(g);function C(P){if(n.debug.checkShaderErrors){let F=r.getProgramInfoLog(g)||"",z=r.getShaderInfoLog(w)||"",G=r.getShaderInfoLog(A)||"",j=F.trim(),W=z.trim(),ie=G.trim(),V=!0,ae=!0;if(r.getProgramParameter(g,r.LINK_STATUS)===!1)if(V=!1,typeof n.debug.onShaderError=="function")n.debug.onShaderError(r,g,w,A);else{let he=Dg(r,w,"vertex"),Te=Dg(r,A,"fragment");console.error("THREE.WebGLProgram: Shader Error "+r.getError()+" - VALIDATE_STATUS "+r.getProgramParameter(g,r.VALIDATE_STATUS)+`

Material Name: `+P.name+`
Material Type: `+P.type+`

Program Info Log: `+j+`
`+he+`
`+Te)}else j!==""?console.warn("THREE.WebGLProgram: Program Info Log:",j):(W===""||ie==="")&&(ae=!1);ae&&(P.diagnostics={runnable:V,programLog:j,vertexShader:{log:W,prefix:m},fragmentShader:{log:ie,prefix:h}})}r.deleteShader(w),r.deleteShader(A),N=new Gs(r,g),S=nw(r,g)}let N;this.getUniforms=function(){return N===void 0&&C(this),N};let S;this.getAttributes=function(){return S===void 0&&C(this),S};let E=t.rendererExtensionParallelShaderCompile===!1;return this.isReady=function(){return E===!1&&(E=r.getProgramParameter(g,XE)),E},this.destroy=function(){i.releaseStatesOfProgram(this),r.deleteProgram(g),this.program=void 0},this.type=t.shaderType,this.name=t.shaderName,this.id=jE++,this.cacheKey=e,this.usedTimes=1,this.program=g,this.vertexShader=w,this.fragmentShader=A,this}var pw=0,ld=class{constructor(){this.shaderCache=new Map,this.materialCache=new Map}update(e){let t=e.vertexShader,i=e.fragmentShader,r=this._getShaderStage(t),s=this._getShaderStage(i),o=this._getShaderCacheForMaterial(e);return o.has(r)===!1&&(o.add(r),r.usedTimes++),o.has(s)===!1&&(o.add(s),s.usedTimes++),this}remove(e){let t=this.materialCache.get(e);for(let i of t)i.usedTimes--,i.usedTimes===0&&this.shaderCache.delete(i.code);return this.materialCache.delete(e),this}getVertexShaderID(e){return this._getShaderStage(e.vertexShader).id}getFragmentShaderID(e){return this._getShaderStage(e.fragmentShader).id}dispose(){this.shaderCache.clear(),this.materialCache.clear()}_getShaderCacheForMaterial(e){let t=this.materialCache,i=t.get(e);return i===void 0&&(i=new Set,t.set(e,i)),i}_getShaderStage(e){let t=this.shaderCache,i=t.get(e);return i===void 0&&(i=new ud(e),t.set(e,i)),i}},ud=class{constructor(e){this.id=pw++,this.code=e,this.usedTimes=0}};function mw(n,e,t,i,r,s,o){let a=new Ns,c=new ld,l=new Set,u=[],d=r.logarithmicDepthBuffer,f=r.vertexTextures,p=r.precision,_={MeshDepthMaterial:"depth",MeshDistanceMaterial:"distanceRGBA",MeshNormalMaterial:"normal",MeshBasicMaterial:"basic",MeshLambertMaterial:"lambert",MeshPhongMaterial:"phong",MeshToonMaterial:"toon",MeshStandardMaterial:"physical",MeshPhysicalMaterial:"physical",MeshMatcapMaterial:"matcap",LineBasicMaterial:"basic",LineDashedMaterial:"dashed",PointsMaterial:"points",ShadowMaterial:"shadow",SpriteMaterial:"sprite"};function g(S){return l.add(S),S===0?"uv":`uv${S}`}function m(S,E,P,F,z){let G=F.fog,j=z.geometry,W=S.isMeshStandardMaterial?F.environment:null,ie=(S.isMeshStandardMaterial?t:e).get(S.envMap||W),V=ie&&ie.mapping===Qo?ie.image.height:null,ae=_[S.type];S.precision!==null&&(p=r.getMaxPrecision(S.precision),p!==S.precision&&console.warn("THREE.WebGLProgram.getParameters:",S.precision,"not supported, using",p,"instead."));let he=j.morphAttributes.position||j.morphAttributes.normal||j.morphAttributes.color,Te=he!==void 0?he.length:0,Ke=0;j.morphAttributes.position!==void 0&&(Ke=1),j.morphAttributes.normal!==void 0&&(Ke=2),j.morphAttributes.color!==void 0&&(Ke=3);let yt,wt,at,q;if(ae){let ct=_i[ae];yt=ct.vertexShader,wt=ct.fragmentShader}else yt=S.vertexShader,wt=S.fragmentShader,c.update(S),at=c.getVertexShaderID(S),q=c.getFragmentShaderID(S);let Z=n.getRenderTarget(),pe=n.state.buffers.depth.getReversed(),Fe=z.isInstancedMesh===!0,we=z.isBatchedMesh===!0,nt=!!S.map,Zt=!!S.matcap,R=!!ie,Tt=!!S.aoMap,Be=!!S.lightMap,Ne=!!S.bumpMap,_e=!!S.normalMap,At=!!S.displacementMap,ye=!!S.emissiveMap,Ge=!!S.metalnessMap,Vt=!!S.roughnessMap,Nt=S.anisotropy>0,T=S.clearcoat>0,b=S.dispersion>0,O=S.iridescence>0,H=S.sheen>0,Y=S.transmission>0,$=Nt&&!!S.anisotropyMap,Ee=T&&!!S.clearcoatMap,re=T&&!!S.clearcoatNormalMap,ve=T&&!!S.clearcoatRoughnessMap,Se=O&&!!S.iridescenceMap,ee=O&&!!S.iridescenceThicknessMap,ue=H&&!!S.sheenColorMap,De=H&&!!S.sheenRoughnessMap,Me=!!S.specularMap,ce=!!S.specularColorMap,$e=!!S.specularIntensityMap,I=Y&&!!S.transmissionMap,te=Y&&!!S.thicknessMap,se=!!S.gradientMap,fe=!!S.alphaMap,J=S.alphaTest>0,X=!!S.alphaHash,ge=!!S.extensions,ke=Fi;S.toneMapped&&(Z===null||Z.isXRRenderTarget===!0)&&(ke=n.toneMapping);let vt={shaderID:ae,shaderType:S.type,shaderName:S.name,vertexShader:yt,fragmentShader:wt,defines:S.defines,customVertexShaderID:at,customFragmentShaderID:q,isRawShaderMaterial:S.isRawShaderMaterial===!0,glslVersion:S.glslVersion,precision:p,batching:we,batchingColor:we&&z._colorsTexture!==null,instancing:Fe,instancingColor:Fe&&z.instanceColor!==null,instancingMorph:Fe&&z.morphTexture!==null,supportsVertexTextures:f,outputColorSpace:Z===null?n.outputColorSpace:Z.isXRRenderTarget===!0?Z.texture.colorSpace:Ur,alphaToCoverage:!!S.alphaToCoverage,map:nt,matcap:Zt,envMap:R,envMapMode:R&&ie.mapping,envMapCubeUVHeight:V,aoMap:Tt,lightMap:Be,bumpMap:Ne,normalMap:_e,displacementMap:f&&At,emissiveMap:ye,normalMapObjectSpace:_e&&S.normalMapType===ig,normalMapTangentSpace:_e&&S.normalMapType===ng,metalnessMap:Ge,roughnessMap:Vt,anisotropy:Nt,anisotropyMap:$,clearcoat:T,clearcoatMap:Ee,clearcoatNormalMap:re,clearcoatRoughnessMap:ve,dispersion:b,iridescence:O,iridescenceMap:Se,iridescenceThicknessMap:ee,sheen:H,sheenColorMap:ue,sheenRoughnessMap:De,specularMap:Me,specularColorMap:ce,specularIntensityMap:$e,transmission:Y,transmissionMap:I,thicknessMap:te,gradientMap:se,opaque:S.transparent===!1&&S.blending===Nr&&S.alphaToCoverage===!1,alphaMap:fe,alphaTest:J,alphaHash:X,combine:S.combine,mapUv:nt&&g(S.map.channel),aoMapUv:Tt&&g(S.aoMap.channel),lightMapUv:Be&&g(S.lightMap.channel),bumpMapUv:Ne&&g(S.bumpMap.channel),normalMapUv:_e&&g(S.normalMap.channel),displacementMapUv:At&&g(S.displacementMap.channel),emissiveMapUv:ye&&g(S.emissiveMap.channel),metalnessMapUv:Ge&&g(S.metalnessMap.channel),roughnessMapUv:Vt&&g(S.roughnessMap.channel),anisotropyMapUv:$&&g(S.anisotropyMap.channel),clearcoatMapUv:Ee&&g(S.clearcoatMap.channel),clearcoatNormalMapUv:re&&g(S.clearcoatNormalMap.channel),clearcoatRoughnessMapUv:ve&&g(S.clearcoatRoughnessMap.channel),iridescenceMapUv:Se&&g(S.iridescenceMap.channel),iridescenceThicknessMapUv:ee&&g(S.iridescenceThicknessMap.channel),sheenColorMapUv:ue&&g(S.sheenColorMap.channel),sheenRoughnessMapUv:De&&g(S.sheenRoughnessMap.channel),specularMapUv:Me&&g(S.specularMap.channel),specularColorMapUv:ce&&g(S.specularColorMap.channel),specularIntensityMapUv:$e&&g(S.specularIntensityMap.channel),transmissionMapUv:I&&g(S.transmissionMap.channel),thicknessMapUv:te&&g(S.thicknessMap.channel),alphaMapUv:fe&&g(S.alphaMap.channel),vertexTangents:!!j.attributes.tangent&&(_e||Nt),vertexColors:S.vertexColors,vertexAlphas:S.vertexColors===!0&&!!j.attributes.color&&j.attributes.color.itemSize===4,pointsUvs:z.isPoints===!0&&!!j.attributes.uv&&(nt||fe),fog:!!G,useFog:S.fog===!0,fogExp2:!!G&&G.isFogExp2,flatShading:S.flatShading===!0&&S.wireframe===!1,sizeAttenuation:S.sizeAttenuation===!0,logarithmicDepthBuffer:d,reversedDepthBuffer:pe,skinning:z.isSkinnedMesh===!0,morphTargets:j.morphAttributes.position!==void 0,morphNormals:j.morphAttributes.normal!==void 0,morphColors:j.morphAttributes.color!==void 0,morphTargetsCount:Te,morphTextureStride:Ke,numDirLights:E.directional.length,numPointLights:E.point.length,numSpotLights:E.spot.length,numSpotLightMaps:E.spotLightMap.length,numRectAreaLights:E.rectArea.length,numHemiLights:E.hemi.length,numDirLightShadows:E.directionalShadowMap.length,numPointLightShadows:E.pointShadowMap.length,numSpotLightShadows:E.spotShadowMap.length,numSpotLightShadowsWithMaps:E.numSpotLightShadowsWithMaps,numLightProbes:E.numLightProbes,numClippingPlanes:o.numPlanes,numClipIntersection:o.numIntersection,dithering:S.dithering,shadowMapEnabled:n.shadowMap.enabled&&P.length>0,shadowMapType:n.shadowMap.type,toneMapping:ke,decodeVideoTexture:nt&&S.map.isVideoTexture===!0&&rt.getTransfer(S.map.colorSpace)===ht,decodeVideoTextureEmissive:ye&&S.emissiveMap.isVideoTexture===!0&&rt.getTransfer(S.emissiveMap.colorSpace)===ht,premultipliedAlpha:S.premultipliedAlpha,doubleSided:S.side===Ln,flipSided:S.side===hn,useDepthPacking:S.depthPacking>=0,depthPacking:S.depthPacking||0,index0AttributeName:S.index0AttributeName,extensionClipCullDistance:ge&&S.extensions.clipCullDistance===!0&&i.has("WEBGL_clip_cull_distance"),extensionMultiDraw:(ge&&S.extensions.multiDraw===!0||we)&&i.has("WEBGL_multi_draw"),rendererExtensionParallelShaderCompile:i.has("KHR_parallel_shader_compile"),customProgramCacheKey:S.customProgramCacheKey()};return vt.vertexUv1s=l.has(1),vt.vertexUv2s=l.has(2),vt.vertexUv3s=l.has(3),l.clear(),vt}function h(S){let E=[];if(S.shaderID?E.push(S.shaderID):(E.push(S.customVertexShaderID),E.push(S.customFragmentShaderID)),S.defines!==void 0)for(let P in S.defines)E.push(P),E.push(S.defines[P]);return S.isRawShaderMaterial===!1&&(y(E,S),x(E,S),E.push(n.outputColorSpace)),E.push(S.customProgramCacheKey),E.join()}function y(S,E){S.push(E.precision),S.push(E.outputColorSpace),S.push(E.envMapMode),S.push(E.envMapCubeUVHeight),S.push(E.mapUv),S.push(E.alphaMapUv),S.push(E.lightMapUv),S.push(E.aoMapUv),S.push(E.bumpMapUv),S.push(E.normalMapUv),S.push(E.displacementMapUv),S.push(E.emissiveMapUv),S.push(E.metalnessMapUv),S.push(E.roughnessMapUv),S.push(E.anisotropyMapUv),S.push(E.clearcoatMapUv),S.push(E.clearcoatNormalMapUv),S.push(E.clearcoatRoughnessMapUv),S.push(E.iridescenceMapUv),S.push(E.iridescenceThicknessMapUv),S.push(E.sheenColorMapUv),S.push(E.sheenRoughnessMapUv),S.push(E.specularMapUv),S.push(E.specularColorMapUv),S.push(E.specularIntensityMapUv),S.push(E.transmissionMapUv),S.push(E.thicknessMapUv),S.push(E.combine),S.push(E.fogExp2),S.push(E.sizeAttenuation),S.push(E.morphTargetsCount),S.push(E.morphAttributeCount),S.push(E.numDirLights),S.push(E.numPointLights),S.push(E.numSpotLights),S.push(E.numSpotLightMaps),S.push(E.numHemiLights),S.push(E.numRectAreaLights),S.push(E.numDirLightShadows),S.push(E.numPointLightShadows),S.push(E.numSpotLightShadows),S.push(E.numSpotLightShadowsWithMaps),S.push(E.numLightProbes),S.push(E.shadowMapType),S.push(E.toneMapping),S.push(E.numClippingPlanes),S.push(E.numClipIntersection),S.push(E.depthPacking)}function x(S,E){a.disableAll(),E.supportsVertexTextures&&a.enable(0),E.instancing&&a.enable(1),E.instancingColor&&a.enable(2),E.instancingMorph&&a.enable(3),E.matcap&&a.enable(4),E.envMap&&a.enable(5),E.normalMapObjectSpace&&a.enable(6),E.normalMapTangentSpace&&a.enable(7),E.clearcoat&&a.enable(8),E.iridescence&&a.enable(9),E.alphaTest&&a.enable(10),E.vertexColors&&a.enable(11),E.vertexAlphas&&a.enable(12),E.vertexUv1s&&a.enable(13),E.vertexUv2s&&a.enable(14),E.vertexUv3s&&a.enable(15),E.vertexTangents&&a.enable(16),E.anisotropy&&a.enable(17),E.alphaHash&&a.enable(18),E.batching&&a.enable(19),E.dispersion&&a.enable(20),E.batchingColor&&a.enable(21),E.gradientMap&&a.enable(22),S.push(a.mask),a.disableAll(),E.fog&&a.enable(0),E.useFog&&a.enable(1),E.flatShading&&a.enable(2),E.logarithmicDepthBuffer&&a.enable(3),E.reversedDepthBuffer&&a.enable(4),E.skinning&&a.enable(5),E.morphTargets&&a.enable(6),E.morphNormals&&a.enable(7),E.morphColors&&a.enable(8),E.premultipliedAlpha&&a.enable(9),E.shadowMapEnabled&&a.enable(10),E.doubleSided&&a.enable(11),E.flipSided&&a.enable(12),E.useDepthPacking&&a.enable(13),E.dithering&&a.enable(14),E.transmission&&a.enable(15),E.sheen&&a.enable(16),E.opaque&&a.enable(17),E.pointsUvs&&a.enable(18),E.decodeVideoTexture&&a.enable(19),E.decodeVideoTextureEmissive&&a.enable(20),E.alphaToCoverage&&a.enable(21),S.push(a.mask)}function v(S){let E=_[S.type],P;if(E){let F=_i[E];P=pg.clone(F.uniforms)}else P=S.uniforms;return P}function w(S,E){let P;for(let F=0,z=u.length;F<z;F++){let G=u[F];if(G.cacheKey===E){P=G,++P.usedTimes;break}}return P===void 0&&(P=new fw(n,E,S,s),u.push(P)),P}function A(S){if(--S.usedTimes===0){let E=u.indexOf(S);u[E]=u[u.length-1],u.pop(),S.destroy()}}function C(S){c.remove(S)}function N(){c.dispose()}return{getParameters:m,getProgramCacheKey:h,getUniforms:v,acquireProgram:w,releaseProgram:A,releaseShaderCache:C,programs:u,dispose:N}}function gw(){let n=new WeakMap;function e(o){return n.has(o)}function t(o){let a=n.get(o);return a===void 0&&(a={},n.set(o,a)),a}function i(o){n.delete(o)}function r(o,a,c){n.get(o)[a]=c}function s(){n=new WeakMap}return{has:e,get:t,remove:i,update:r,dispose:s}}function _w(n,e){return n.groupOrder!==e.groupOrder?n.groupOrder-e.groupOrder:n.renderOrder!==e.renderOrder?n.renderOrder-e.renderOrder:n.material.id!==e.material.id?n.material.id-e.material.id:n.z!==e.z?n.z-e.z:n.id-e.id}function Fg(n,e){return n.groupOrder!==e.groupOrder?n.groupOrder-e.groupOrder:n.renderOrder!==e.renderOrder?n.renderOrder-e.renderOrder:n.z!==e.z?e.z-n.z:n.id-e.id}function kg(){let n=[],e=0,t=[],i=[],r=[];function s(){e=0,t.length=0,i.length=0,r.length=0}function o(d,f,p,_,g,m){let h=n[e];return h===void 0?(h={id:d.id,object:d,geometry:f,material:p,groupOrder:_,renderOrder:d.renderOrder,z:g,group:m},n[e]=h):(h.id=d.id,h.object=d,h.geometry=f,h.material=p,h.groupOrder=_,h.renderOrder=d.renderOrder,h.z=g,h.group=m),e++,h}function a(d,f,p,_,g,m){let h=o(d,f,p,_,g,m);p.transmission>0?i.push(h):p.transparent===!0?r.push(h):t.push(h)}function c(d,f,p,_,g,m){let h=o(d,f,p,_,g,m);p.transmission>0?i.unshift(h):p.transparent===!0?r.unshift(h):t.unshift(h)}function l(d,f){t.length>1&&t.sort(d||_w),i.length>1&&i.sort(f||Fg),r.length>1&&r.sort(f||Fg)}function u(){for(let d=e,f=n.length;d<f;d++){let p=n[d];if(p.id===null)break;p.id=null,p.object=null,p.geometry=null,p.material=null,p.group=null}}return{opaque:t,transmissive:i,transparent:r,init:s,push:a,unshift:c,finish:u,sort:l}}function yw(){let n=new WeakMap;function e(i,r){let s=n.get(i),o;return s===void 0?(o=new kg,n.set(i,[o])):r>=s.length?(o=new kg,s.push(o)):o=s[r],o}function t(){n=new WeakMap}return{get:e,dispose:t}}function vw(){let n={};return{get:function(e){if(n[e.id]!==void 0)return n[e.id];let t;switch(e.type){case"DirectionalLight":t={direction:new D,color:new Je};break;case"SpotLight":t={position:new D,direction:new D,color:new Je,distance:0,coneCos:0,penumbraCos:0,decay:0};break;case"PointLight":t={position:new D,color:new Je,distance:0,decay:0};break;case"HemisphereLight":t={direction:new D,skyColor:new Je,groundColor:new Je};break;case"RectAreaLight":t={color:new Je,position:new D,halfWidth:new D,halfHeight:new D};break}return n[e.id]=t,t}}}function xw(){let n={};return{get:function(e){if(n[e.id]!==void 0)return n[e.id];let t;switch(e.type){case"DirectionalLight":t={shadowIntensity:1,shadowBias:0,shadowNormalBias:0,shadowRadius:1,shadowMapSize:new Re};break;case"SpotLight":t={shadowIntensity:1,shadowBias:0,shadowNormalBias:0,shadowRadius:1,shadowMapSize:new Re};break;case"PointLight":t={shadowIntensity:1,shadowBias:0,shadowNormalBias:0,shadowRadius:1,shadowMapSize:new Re,shadowCameraNear:1,shadowCameraFar:1e3};break}return n[e.id]=t,t}}}var bw=0;function Sw(n,e){return(e.castShadow?2:0)-(n.castShadow?2:0)+(e.map?1:0)-(n.map?1:0)}function Mw(n){let e=new vw,t=xw(),i={version:0,hash:{directionalLength:-1,pointLength:-1,spotLength:-1,rectAreaLength:-1,hemiLength:-1,numDirectionalShadows:-1,numPointShadows:-1,numSpotShadows:-1,numSpotMaps:-1,numLightProbes:-1},ambient:[0,0,0],probe:[],directional:[],directionalShadow:[],directionalShadowMap:[],directionalShadowMatrix:[],spot:[],spotLightMap:[],spotShadow:[],spotShadowMap:[],spotLightMatrix:[],rectArea:[],rectAreaLTC1:null,rectAreaLTC2:null,point:[],pointShadow:[],pointShadowMap:[],pointShadowMatrix:[],hemi:[],numSpotLightShadowsWithMaps:0,numLightProbes:0};for(let l=0;l<9;l++)i.probe.push(new D);let r=new D,s=new dt,o=new dt;function a(l){let u=0,d=0,f=0;for(let S=0;S<9;S++)i.probe[S].set(0,0,0);let p=0,_=0,g=0,m=0,h=0,y=0,x=0,v=0,w=0,A=0,C=0;l.sort(Sw);for(let S=0,E=l.length;S<E;S++){let P=l[S],F=P.color,z=P.intensity,G=P.distance,j=P.shadow&&P.shadow.map?P.shadow.map.texture:null;if(P.isAmbientLight)u+=F.r*z,d+=F.g*z,f+=F.b*z;else if(P.isLightProbe){for(let W=0;W<9;W++)i.probe[W].addScaledVector(P.sh.coefficients[W],z);C++}else if(P.isDirectionalLight){let W=e.get(P);if(W.color.copy(P.color).multiplyScalar(P.intensity),P.castShadow){let ie=P.shadow,V=t.get(P);V.shadowIntensity=ie.intensity,V.shadowBias=ie.bias,V.shadowNormalBias=ie.normalBias,V.shadowRadius=ie.radius,V.shadowMapSize=ie.mapSize,i.directionalShadow[p]=V,i.directionalShadowMap[p]=j,i.directionalShadowMatrix[p]=P.shadow.matrix,y++}i.directional[p]=W,p++}else if(P.isSpotLight){let W=e.get(P);W.position.setFromMatrixPosition(P.matrixWorld),W.color.copy(F).multiplyScalar(z),W.distance=G,W.coneCos=Math.cos(P.angle),W.penumbraCos=Math.cos(P.angle*(1-P.penumbra)),W.decay=P.decay,i.spot[g]=W;let ie=P.shadow;if(P.map&&(i.spotLightMap[w]=P.map,w++,ie.updateMatrices(P),P.castShadow&&A++),i.spotLightMatrix[g]=ie.matrix,P.castShadow){let V=t.get(P);V.shadowIntensity=ie.intensity,V.shadowBias=ie.bias,V.shadowNormalBias=ie.normalBias,V.shadowRadius=ie.radius,V.shadowMapSize=ie.mapSize,i.spotShadow[g]=V,i.spotShadowMap[g]=j,v++}g++}else if(P.isRectAreaLight){let W=e.get(P);W.color.copy(F).multiplyScalar(z),W.halfWidth.set(P.width*.5,0,0),W.halfHeight.set(0,P.height*.5,0),i.rectArea[m]=W,m++}else if(P.isPointLight){let W=e.get(P);if(W.color.copy(P.color).multiplyScalar(P.intensity),W.distance=P.distance,W.decay=P.decay,P.castShadow){let ie=P.shadow,V=t.get(P);V.shadowIntensity=ie.intensity,V.shadowBias=ie.bias,V.shadowNormalBias=ie.normalBias,V.shadowRadius=ie.radius,V.shadowMapSize=ie.mapSize,V.shadowCameraNear=ie.camera.near,V.shadowCameraFar=ie.camera.far,i.pointShadow[_]=V,i.pointShadowMap[_]=j,i.pointShadowMatrix[_]=P.shadow.matrix,x++}i.point[_]=W,_++}else if(P.isHemisphereLight){let W=e.get(P);W.skyColor.copy(P.color).multiplyScalar(z),W.groundColor.copy(P.groundColor).multiplyScalar(z),i.hemi[h]=W,h++}}m>0&&(n.has("OES_texture_float_linear")===!0?(i.rectAreaLTC1=oe.LTC_FLOAT_1,i.rectAreaLTC2=oe.LTC_FLOAT_2):(i.rectAreaLTC1=oe.LTC_HALF_1,i.rectAreaLTC2=oe.LTC_HALF_2)),i.ambient[0]=u,i.ambient[1]=d,i.ambient[2]=f;let N=i.hash;(N.directionalLength!==p||N.pointLength!==_||N.spotLength!==g||N.rectAreaLength!==m||N.hemiLength!==h||N.numDirectionalShadows!==y||N.numPointShadows!==x||N.numSpotShadows!==v||N.numSpotMaps!==w||N.numLightProbes!==C)&&(i.directional.length=p,i.spot.length=g,i.rectArea.length=m,i.point.length=_,i.hemi.length=h,i.directionalShadow.length=y,i.directionalShadowMap.length=y,i.pointShadow.length=x,i.pointShadowMap.length=x,i.spotShadow.length=v,i.spotShadowMap.length=v,i.directionalShadowMatrix.length=y,i.pointShadowMatrix.length=x,i.spotLightMatrix.length=v+w-A,i.spotLightMap.length=w,i.numSpotLightShadowsWithMaps=A,i.numLightProbes=C,N.directionalLength=p,N.pointLength=_,N.spotLength=g,N.rectAreaLength=m,N.hemiLength=h,N.numDirectionalShadows=y,N.numPointShadows=x,N.numSpotShadows=v,N.numSpotMaps=w,N.numLightProbes=C,i.version=bw++)}function c(l,u){let d=0,f=0,p=0,_=0,g=0,m=u.matrixWorldInverse;for(let h=0,y=l.length;h<y;h++){let x=l[h];if(x.isDirectionalLight){let v=i.directional[d];v.direction.setFromMatrixPosition(x.matrixWorld),r.setFromMatrixPosition(x.target.matrixWorld),v.direction.sub(r),v.direction.transformDirection(m),d++}else if(x.isSpotLight){let v=i.spot[p];v.position.setFromMatrixPosition(x.matrixWorld),v.position.applyMatrix4(m),v.direction.setFromMatrixPosition(x.matrixWorld),r.setFromMatrixPosition(x.target.matrixWorld),v.direction.sub(r),v.direction.transformDirection(m),p++}else if(x.isRectAreaLight){let v=i.rectArea[_];v.position.setFromMatrixPosition(x.matrixWorld),v.position.applyMatrix4(m),o.identity(),s.copy(x.matrixWorld),s.premultiply(m),o.extractRotation(s),v.halfWidth.set(x.width*.5,0,0),v.halfHeight.set(0,x.height*.5,0),v.halfWidth.applyMatrix4(o),v.halfHeight.applyMatrix4(o),_++}else if(x.isPointLight){let v=i.point[f];v.position.setFromMatrixPosition(x.matrixWorld),v.position.applyMatrix4(m),f++}else if(x.isHemisphereLight){let v=i.hemi[g];v.direction.setFromMatrixPosition(x.matrixWorld),v.direction.transformDirection(m),g++}}}return{setup:a,setupView:c,state:i}}function Bg(n){let e=new Mw(n),t=[],i=[];function r(u){l.camera=u,t.length=0,i.length=0}function s(u){t.push(u)}function o(u){i.push(u)}function a(){e.setup(t)}function c(u){e.setupView(t,u)}let l={lightsArray:t,shadowsArray:i,camera:null,lights:e,transmissionRenderTarget:{}};return{init:r,state:l,setupLights:a,setupLightsView:c,pushLight:s,pushShadow:o}}function Ew(n){let e=new WeakMap;function t(r,s=0){let o=e.get(r),a;return o===void 0?(a=new Bg(n),e.set(r,[a])):s>=o.length?(a=new Bg(n),o.push(a)):a=o[s],a}function i(){e=new WeakMap}return{get:t,dispose:i}}var ww=`void main() {
	gl_Position = vec4( position, 1.0 );
}`,Tw=`uniform sampler2D shadow_pass;
uniform vec2 resolution;
uniform float radius;
#include <packing>
void main() {
	const float samples = float( VSM_SAMPLES );
	float mean = 0.0;
	float squared_mean = 0.0;
	float uvStride = samples <= 1.0 ? 0.0 : 2.0 / ( samples - 1.0 );
	float uvStart = samples <= 1.0 ? 0.0 : - 1.0;
	for ( float i = 0.0; i < samples; i ++ ) {
		float uvOffset = uvStart + i * uvStride;
		#ifdef HORIZONTAL_PASS
			vec2 distribution = unpackRGBATo2Half( texture2D( shadow_pass, ( gl_FragCoord.xy + vec2( uvOffset, 0.0 ) * radius ) / resolution ) );
			mean += distribution.x;
			squared_mean += distribution.y * distribution.y + distribution.x * distribution.x;
		#else
			float depth = unpackRGBAToDepth( texture2D( shadow_pass, ( gl_FragCoord.xy + vec2( 0.0, uvOffset ) * radius ) / resolution ) );
			mean += depth;
			squared_mean += depth * depth;
		#endif
	}
	mean = mean / samples;
	squared_mean = squared_mean / samples;
	float std_dev = sqrt( squared_mean - mean * mean );
	gl_FragColor = pack2HalfToRGBA( vec2( mean, std_dev ) );
}`;function Aw(n,e,t){let i=new $o,r=new Re,s=new Re,o=new It,a=new $c({depthPacking:tg}),c=new Hc,l={},u=t.maxTextureSize,d={[Ni]:hn,[hn]:Ni,[Ln]:Ln},f=new ei({defines:{VSM_SAMPLES:8},uniforms:{shadow_pass:{value:null},resolution:{value:new Re},radius:{value:4}},vertexShader:ww,fragmentShader:Tw}),p=f.clone();p.defines.HORIZONTAL_PASS=1;let _=new Ft;_.setAttribute("position",new un(new Float32Array([-1,-1,.5,3,-1,.5,-1,3,.5]),3));let g=new qt(_,f),m=this;this.enabled=!1,this.autoUpdate=!0,this.needsUpdate=!1,this.type=Dh;let h=this.type;this.render=function(A,C,N){if(m.enabled===!1||m.autoUpdate===!1&&m.needsUpdate===!1||A.length===0)return;let S=n.getRenderTarget(),E=n.getActiveCubeFace(),P=n.getActiveMipmapLevel(),F=n.state;F.setBlending(Oi),F.buffers.depth.getReversed()===!0?F.buffers.color.setClear(0,0,0,0):F.buffers.color.setClear(1,1,1,1),F.buffers.depth.setTest(!0),F.setScissorTest(!1);let z=h!==mi&&this.type===mi,G=h===mi&&this.type!==mi;for(let j=0,W=A.length;j<W;j++){let ie=A[j],V=ie.shadow;if(V===void 0){console.warn("THREE.WebGLShadowMap:",ie,"has no shadow.");continue}if(V.autoUpdate===!1&&V.needsUpdate===!1)continue;r.copy(V.mapSize);let ae=V.getFrameExtents();if(r.multiply(ae),s.copy(V.mapSize),(r.x>u||r.y>u)&&(r.x>u&&(s.x=Math.floor(u/ae.x),r.x=s.x*ae.x,V.mapSize.x=s.x),r.y>u&&(s.y=Math.floor(u/ae.y),r.y=s.y*ae.y,V.mapSize.y=s.y)),V.map===null||z===!0||G===!0){let Te=this.type!==mi?{minFilter:_n,magFilter:_n}:{};V.map!==null&&V.map.dispose(),V.map=new ui(r.x,r.y,Te),V.map.texture.name=ie.name+".shadowMap",V.camera.updateProjectionMatrix()}n.setRenderTarget(V.map),n.clear();let he=V.getViewportCount();for(let Te=0;Te<he;Te++){let Ke=V.getViewport(Te);o.set(s.x*Ke.x,s.y*Ke.y,s.x*Ke.z,s.y*Ke.w),F.viewport(o),V.updateMatrices(ie,Te),i=V.getFrustum(),v(C,N,V.camera,ie,this.type)}V.isPointLightShadow!==!0&&this.type===mi&&y(V,N),V.needsUpdate=!1}h=this.type,m.needsUpdate=!1,n.setRenderTarget(S,E,P)};function y(A,C){let N=e.update(g);f.defines.VSM_SAMPLES!==A.blurSamples&&(f.defines.VSM_SAMPLES=A.blurSamples,p.defines.VSM_SAMPLES=A.blurSamples,f.needsUpdate=!0,p.needsUpdate=!0),A.mapPass===null&&(A.mapPass=new ui(r.x,r.y)),f.uniforms.shadow_pass.value=A.map.texture,f.uniforms.resolution.value=A.mapSize,f.uniforms.radius.value=A.radius,n.setRenderTarget(A.mapPass),n.clear(),n.renderBufferDirect(C,null,N,f,g,null),p.uniforms.shadow_pass.value=A.mapPass.texture,p.uniforms.resolution.value=A.mapSize,p.uniforms.radius.value=A.radius,n.setRenderTarget(A.map),n.clear(),n.renderBufferDirect(C,null,N,p,g,null)}function x(A,C,N,S){let E=null,P=N.isPointLight===!0?A.customDistanceMaterial:A.customDepthMaterial;if(P!==void 0)E=P;else if(E=N.isPointLight===!0?c:a,n.localClippingEnabled&&C.clipShadows===!0&&Array.isArray(C.clippingPlanes)&&C.clippingPlanes.length!==0||C.displacementMap&&C.displacementScale!==0||C.alphaMap&&C.alphaTest>0||C.map&&C.alphaTest>0||C.alphaToCoverage===!0){let F=E.uuid,z=C.uuid,G=l[F];G===void 0&&(G={},l[F]=G);let j=G[z];j===void 0&&(j=E.clone(),G[z]=j,C.addEventListener("dispose",w)),E=j}if(E.visible=C.visible,E.wireframe=C.wireframe,S===mi?E.side=C.shadowSide!==null?C.shadowSide:C.side:E.side=C.shadowSide!==null?C.shadowSide:d[C.side],E.alphaMap=C.alphaMap,E.alphaTest=C.alphaToCoverage===!0?.5:C.alphaTest,E.map=C.map,E.clipShadows=C.clipShadows,E.clippingPlanes=C.clippingPlanes,E.clipIntersection=C.clipIntersection,E.displacementMap=C.displacementMap,E.displacementScale=C.displacementScale,E.displacementBias=C.displacementBias,E.wireframeLinewidth=C.wireframeLinewidth,E.linewidth=C.linewidth,N.isPointLight===!0&&E.isMeshDistanceMaterial===!0){let F=n.properties.get(E);F.light=N}return E}function v(A,C,N,S,E){if(A.visible===!1)return;if(A.layers.test(C.layers)&&(A.isMesh||A.isLine||A.isPoints)&&(A.castShadow||A.receiveShadow&&E===mi)&&(!A.frustumCulled||i.intersectsObject(A))){A.modelViewMatrix.multiplyMatrices(N.matrixWorldInverse,A.matrixWorld);let z=e.update(A),G=A.material;if(Array.isArray(G)){let j=z.groups;for(let W=0,ie=j.length;W<ie;W++){let V=j[W],ae=G[V.materialIndex];if(ae&&ae.visible){let he=x(A,ae,S,E);A.onBeforeShadow(n,A,C,N,z,he,V),n.renderBufferDirect(N,null,z,he,A,V),A.onAfterShadow(n,A,C,N,z,he,V)}}}else if(G.visible){let j=x(A,G,S,E);A.onBeforeShadow(n,A,C,N,z,j,null),n.renderBufferDirect(N,null,z,j,A,null),A.onAfterShadow(n,A,C,N,z,j,null)}}let F=A.children;for(let z=0,G=F.length;z<G;z++)v(F[z],C,N,S,E)}function w(A){A.target.removeEventListener("dispose",w);for(let N in l){let S=l[N],E=A.target.uuid;E in S&&(S[E].dispose(),delete S[E])}}}var Rw={[tl]:nl,[il]:ol,[rl]:al,[Lr]:sl,[nl]:tl,[ol]:il,[al]:rl,[sl]:Lr};function Cw(n,e){function t(){let I=!1,te=new It,se=null,fe=new It(0,0,0,0);return{setMask:function(J){se!==J&&!I&&(n.colorMask(J,J,J,J),se=J)},setLocked:function(J){I=J},setClear:function(J,X,ge,ke,vt){vt===!0&&(J*=ke,X*=ke,ge*=ke),te.set(J,X,ge,ke),fe.equals(te)===!1&&(n.clearColor(J,X,ge,ke),fe.copy(te))},reset:function(){I=!1,se=null,fe.set(-1,0,0,0)}}}function i(){let I=!1,te=!1,se=null,fe=null,J=null;return{setReversed:function(X){if(te!==X){let ge=e.get("EXT_clip_control");X?ge.clipControlEXT(ge.LOWER_LEFT_EXT,ge.ZERO_TO_ONE_EXT):ge.clipControlEXT(ge.LOWER_LEFT_EXT,ge.NEGATIVE_ONE_TO_ONE_EXT),te=X;let ke=J;J=null,this.setClear(ke)}},getReversed:function(){return te},setTest:function(X){X?Z(n.DEPTH_TEST):pe(n.DEPTH_TEST)},setMask:function(X){se!==X&&!I&&(n.depthMask(X),se=X)},setFunc:function(X){if(te&&(X=Rw[X]),fe!==X){switch(X){case tl:n.depthFunc(n.NEVER);break;case nl:n.depthFunc(n.ALWAYS);break;case il:n.depthFunc(n.LESS);break;case Lr:n.depthFunc(n.LEQUAL);break;case rl:n.depthFunc(n.EQUAL);break;case sl:n.depthFunc(n.GEQUAL);break;case ol:n.depthFunc(n.GREATER);break;case al:n.depthFunc(n.NOTEQUAL);break;default:n.depthFunc(n.LEQUAL)}fe=X}},setLocked:function(X){I=X},setClear:function(X){J!==X&&(te&&(X=1-X),n.clearDepth(X),J=X)},reset:function(){I=!1,se=null,fe=null,J=null,te=!1}}}function r(){let I=!1,te=null,se=null,fe=null,J=null,X=null,ge=null,ke=null,vt=null;return{setTest:function(ct){I||(ct?Z(n.STENCIL_TEST):pe(n.STENCIL_TEST))},setMask:function(ct){te!==ct&&!I&&(n.stencilMask(ct),te=ct)},setFunc:function(ct,Mi,ci){(se!==ct||fe!==Mi||J!==ci)&&(n.stencilFunc(ct,Mi,ci),se=ct,fe=Mi,J=ci)},setOp:function(ct,Mi,ci){(X!==ct||ge!==Mi||ke!==ci)&&(n.stencilOp(ct,Mi,ci),X=ct,ge=Mi,ke=ci)},setLocked:function(ct){I=ct},setClear:function(ct){vt!==ct&&(n.clearStencil(ct),vt=ct)},reset:function(){I=!1,te=null,se=null,fe=null,J=null,X=null,ge=null,ke=null,vt=null}}}let s=new t,o=new i,a=new r,c=new WeakMap,l=new WeakMap,u={},d={},f=new WeakMap,p=[],_=null,g=!1,m=null,h=null,y=null,x=null,v=null,w=null,A=null,C=new Je(0,0,0),N=0,S=!1,E=null,P=null,F=null,z=null,G=null,j=n.getParameter(n.MAX_COMBINED_TEXTURE_IMAGE_UNITS),W=!1,ie=0,V=n.getParameter(n.VERSION);V.indexOf("WebGL")!==-1?(ie=parseFloat(/^WebGL (\d)/.exec(V)[1]),W=ie>=1):V.indexOf("OpenGL ES")!==-1&&(ie=parseFloat(/^OpenGL ES (\d)/.exec(V)[1]),W=ie>=2);let ae=null,he={},Te=n.getParameter(n.SCISSOR_BOX),Ke=n.getParameter(n.VIEWPORT),yt=new It().fromArray(Te),wt=new It().fromArray(Ke);function at(I,te,se,fe){let J=new Uint8Array(4),X=n.createTexture();n.bindTexture(I,X),n.texParameteri(I,n.TEXTURE_MIN_FILTER,n.NEAREST),n.texParameteri(I,n.TEXTURE_MAG_FILTER,n.NEAREST);for(let ge=0;ge<se;ge++)I===n.TEXTURE_3D||I===n.TEXTURE_2D_ARRAY?n.texImage3D(te,0,n.RGBA,1,1,fe,0,n.RGBA,n.UNSIGNED_BYTE,J):n.texImage2D(te+ge,0,n.RGBA,1,1,0,n.RGBA,n.UNSIGNED_BYTE,J);return X}let q={};q[n.TEXTURE_2D]=at(n.TEXTURE_2D,n.TEXTURE_2D,1),q[n.TEXTURE_CUBE_MAP]=at(n.TEXTURE_CUBE_MAP,n.TEXTURE_CUBE_MAP_POSITIVE_X,6),q[n.TEXTURE_2D_ARRAY]=at(n.TEXTURE_2D_ARRAY,n.TEXTURE_2D_ARRAY,1,1),q[n.TEXTURE_3D]=at(n.TEXTURE_3D,n.TEXTURE_3D,1,1),s.setClear(0,0,0,1),o.setClear(1),a.setClear(0),Z(n.DEPTH_TEST),o.setFunc(Lr),Ne(!1),_e(Ih),Z(n.CULL_FACE),Tt(Oi);function Z(I){u[I]!==!0&&(n.enable(I),u[I]=!0)}function pe(I){u[I]!==!1&&(n.disable(I),u[I]=!1)}function Fe(I,te){return d[I]!==te?(n.bindFramebuffer(I,te),d[I]=te,I===n.DRAW_FRAMEBUFFER&&(d[n.FRAMEBUFFER]=te),I===n.FRAMEBUFFER&&(d[n.DRAW_FRAMEBUFFER]=te),!0):!1}function we(I,te){let se=p,fe=!1;if(I){se=f.get(te),se===void 0&&(se=[],f.set(te,se));let J=I.textures;if(se.length!==J.length||se[0]!==n.COLOR_ATTACHMENT0){for(let X=0,ge=J.length;X<ge;X++)se[X]=n.COLOR_ATTACHMENT0+X;se.length=J.length,fe=!0}}else se[0]!==n.BACK&&(se[0]=n.BACK,fe=!0);fe&&n.drawBuffers(se)}function nt(I){return _!==I?(n.useProgram(I),_=I,!0):!1}let Zt={[nr]:n.FUNC_ADD,[Am]:n.FUNC_SUBTRACT,[Rm]:n.FUNC_REVERSE_SUBTRACT};Zt[Cm]=n.MIN,Zt[Pm]=n.MAX;let R={[Im]:n.ZERO,[Dm]:n.ONE,[Nm]:n.SRC_COLOR,[Tc]:n.SRC_ALPHA,[Bm]:n.SRC_ALPHA_SATURATE,[Fm]:n.DST_COLOR,[Um]:n.DST_ALPHA,[Lm]:n.ONE_MINUS_SRC_COLOR,[Ac]:n.ONE_MINUS_SRC_ALPHA,[km]:n.ONE_MINUS_DST_COLOR,[Om]:n.ONE_MINUS_DST_ALPHA,[zm]:n.CONSTANT_COLOR,[Vm]:n.ONE_MINUS_CONSTANT_COLOR,[$m]:n.CONSTANT_ALPHA,[Hm]:n.ONE_MINUS_CONSTANT_ALPHA};function Tt(I,te,se,fe,J,X,ge,ke,vt,ct){if(I===Oi){g===!0&&(pe(n.BLEND),g=!1);return}if(g===!1&&(Z(n.BLEND),g=!0),I!==Tm){if(I!==m||ct!==S){if((h!==nr||v!==nr)&&(n.blendEquation(n.FUNC_ADD),h=nr,v=nr),ct)switch(I){case Nr:n.blendFuncSeparate(n.ONE,n.ONE_MINUS_SRC_ALPHA,n.ONE,n.ONE_MINUS_SRC_ALPHA);break;case Nh:n.blendFunc(n.ONE,n.ONE);break;case Lh:n.blendFuncSeparate(n.ZERO,n.ONE_MINUS_SRC_COLOR,n.ZERO,n.ONE);break;case Uh:n.blendFuncSeparate(n.DST_COLOR,n.ONE_MINUS_SRC_ALPHA,n.ZERO,n.ONE);break;default:console.error("THREE.WebGLState: Invalid blending: ",I);break}else switch(I){case Nr:n.blendFuncSeparate(n.SRC_ALPHA,n.ONE_MINUS_SRC_ALPHA,n.ONE,n.ONE_MINUS_SRC_ALPHA);break;case Nh:n.blendFuncSeparate(n.SRC_ALPHA,n.ONE,n.ONE,n.ONE);break;case Lh:console.error("THREE.WebGLState: SubtractiveBlending requires material.premultipliedAlpha = true");break;case Uh:console.error("THREE.WebGLState: MultiplyBlending requires material.premultipliedAlpha = true");break;default:console.error("THREE.WebGLState: Invalid blending: ",I);break}y=null,x=null,w=null,A=null,C.set(0,0,0),N=0,m=I,S=ct}return}J=J||te,X=X||se,ge=ge||fe,(te!==h||J!==v)&&(n.blendEquationSeparate(Zt[te],Zt[J]),h=te,v=J),(se!==y||fe!==x||X!==w||ge!==A)&&(n.blendFuncSeparate(R[se],R[fe],R[X],R[ge]),y=se,x=fe,w=X,A=ge),(ke.equals(C)===!1||vt!==N)&&(n.blendColor(ke.r,ke.g,ke.b,vt),C.copy(ke),N=vt),m=I,S=!1}function Be(I,te){I.side===Ln?pe(n.CULL_FACE):Z(n.CULL_FACE);let se=I.side===hn;te&&(se=!se),Ne(se),I.blending===Nr&&I.transparent===!1?Tt(Oi):Tt(I.blending,I.blendEquation,I.blendSrc,I.blendDst,I.blendEquationAlpha,I.blendSrcAlpha,I.blendDstAlpha,I.blendColor,I.blendAlpha,I.premultipliedAlpha),o.setFunc(I.depthFunc),o.setTest(I.depthTest),o.setMask(I.depthWrite),s.setMask(I.colorWrite);let fe=I.stencilWrite;a.setTest(fe),fe&&(a.setMask(I.stencilWriteMask),a.setFunc(I.stencilFunc,I.stencilRef,I.stencilFuncMask),a.setOp(I.stencilFail,I.stencilZFail,I.stencilZPass)),ye(I.polygonOffset,I.polygonOffsetFactor,I.polygonOffsetUnits),I.alphaToCoverage===!0?Z(n.SAMPLE_ALPHA_TO_COVERAGE):pe(n.SAMPLE_ALPHA_TO_COVERAGE)}function Ne(I){E!==I&&(I?n.frontFace(n.CW):n.frontFace(n.CCW),E=I)}function _e(I){I!==Mm?(Z(n.CULL_FACE),I!==P&&(I===Ih?n.cullFace(n.BACK):I===Em?n.cullFace(n.FRONT):n.cullFace(n.FRONT_AND_BACK))):pe(n.CULL_FACE),P=I}function At(I){I!==F&&(W&&n.lineWidth(I),F=I)}function ye(I,te,se){I?(Z(n.POLYGON_OFFSET_FILL),(z!==te||G!==se)&&(n.polygonOffset(te,se),z=te,G=se)):pe(n.POLYGON_OFFSET_FILL)}function Ge(I){I?Z(n.SCISSOR_TEST):pe(n.SCISSOR_TEST)}function Vt(I){I===void 0&&(I=n.TEXTURE0+j-1),ae!==I&&(n.activeTexture(I),ae=I)}function Nt(I,te,se){se===void 0&&(ae===null?se=n.TEXTURE0+j-1:se=ae);let fe=he[se];fe===void 0&&(fe={type:void 0,texture:void 0},he[se]=fe),(fe.type!==I||fe.texture!==te)&&(ae!==se&&(n.activeTexture(se),ae=se),n.bindTexture(I,te||q[I]),fe.type=I,fe.texture=te)}function T(){let I=he[ae];I!==void 0&&I.type!==void 0&&(n.bindTexture(I.type,null),I.type=void 0,I.texture=void 0)}function b(){try{n.compressedTexImage2D(...arguments)}catch(I){console.error("THREE.WebGLState:",I)}}function O(){try{n.compressedTexImage3D(...arguments)}catch(I){console.error("THREE.WebGLState:",I)}}function H(){try{n.texSubImage2D(...arguments)}catch(I){console.error("THREE.WebGLState:",I)}}function Y(){try{n.texSubImage3D(...arguments)}catch(I){console.error("THREE.WebGLState:",I)}}function $(){try{n.compressedTexSubImage2D(...arguments)}catch(I){console.error("THREE.WebGLState:",I)}}function Ee(){try{n.compressedTexSubImage3D(...arguments)}catch(I){console.error("THREE.WebGLState:",I)}}function re(){try{n.texStorage2D(...arguments)}catch(I){console.error("THREE.WebGLState:",I)}}function ve(){try{n.texStorage3D(...arguments)}catch(I){console.error("THREE.WebGLState:",I)}}function Se(){try{n.texImage2D(...arguments)}catch(I){console.error("THREE.WebGLState:",I)}}function ee(){try{n.texImage3D(...arguments)}catch(I){console.error("THREE.WebGLState:",I)}}function ue(I){yt.equals(I)===!1&&(n.scissor(I.x,I.y,I.z,I.w),yt.copy(I))}function De(I){wt.equals(I)===!1&&(n.viewport(I.x,I.y,I.z,I.w),wt.copy(I))}function Me(I,te){let se=l.get(te);se===void 0&&(se=new WeakMap,l.set(te,se));let fe=se.get(I);fe===void 0&&(fe=n.getUniformBlockIndex(te,I.name),se.set(I,fe))}function ce(I,te){let fe=l.get(te).get(I);c.get(te)!==fe&&(n.uniformBlockBinding(te,fe,I.__bindingPointIndex),c.set(te,fe))}function $e(){n.disable(n.BLEND),n.disable(n.CULL_FACE),n.disable(n.DEPTH_TEST),n.disable(n.POLYGON_OFFSET_FILL),n.disable(n.SCISSOR_TEST),n.disable(n.STENCIL_TEST),n.disable(n.SAMPLE_ALPHA_TO_COVERAGE),n.blendEquation(n.FUNC_ADD),n.blendFunc(n.ONE,n.ZERO),n.blendFuncSeparate(n.ONE,n.ZERO,n.ONE,n.ZERO),n.blendColor(0,0,0,0),n.colorMask(!0,!0,!0,!0),n.clearColor(0,0,0,0),n.depthMask(!0),n.depthFunc(n.LESS),o.setReversed(!1),n.clearDepth(1),n.stencilMask(4294967295),n.stencilFunc(n.ALWAYS,0,4294967295),n.stencilOp(n.KEEP,n.KEEP,n.KEEP),n.clearStencil(0),n.cullFace(n.BACK),n.frontFace(n.CCW),n.polygonOffset(0,0),n.activeTexture(n.TEXTURE0),n.bindFramebuffer(n.FRAMEBUFFER,null),n.bindFramebuffer(n.DRAW_FRAMEBUFFER,null),n.bindFramebuffer(n.READ_FRAMEBUFFER,null),n.useProgram(null),n.lineWidth(1),n.scissor(0,0,n.canvas.width,n.canvas.height),n.viewport(0,0,n.canvas.width,n.canvas.height),u={},ae=null,he={},d={},f=new WeakMap,p=[],_=null,g=!1,m=null,h=null,y=null,x=null,v=null,w=null,A=null,C=new Je(0,0,0),N=0,S=!1,E=null,P=null,F=null,z=null,G=null,yt.set(0,0,n.canvas.width,n.canvas.height),wt.set(0,0,n.canvas.width,n.canvas.height),s.reset(),o.reset(),a.reset()}return{buffers:{color:s,depth:o,stencil:a},enable:Z,disable:pe,bindFramebuffer:Fe,drawBuffers:we,useProgram:nt,setBlending:Tt,setMaterial:Be,setFlipSided:Ne,setCullFace:_e,setLineWidth:At,setPolygonOffset:ye,setScissorTest:Ge,activeTexture:Vt,bindTexture:Nt,unbindTexture:T,compressedTexImage2D:b,compressedTexImage3D:O,texImage2D:Se,texImage3D:ee,updateUBOMapping:Me,uniformBlockBinding:ce,texStorage2D:re,texStorage3D:ve,texSubImage2D:H,texSubImage3D:Y,compressedTexSubImage2D:$,compressedTexSubImage3D:Ee,scissor:ue,viewport:De,reset:$e}}function Pw(n,e,t,i,r,s,o){let a=e.has("WEBGL_multisampled_render_to_texture")?e.get("WEBGL_multisampled_render_to_texture"):null,c=typeof navigator>"u"?!1:/OculusBrowser/g.test(navigator.userAgent),l=new Re,u=new WeakMap,d,f=new WeakMap,p=!1;try{p=typeof OffscreenCanvas<"u"&&new OffscreenCanvas(1,1).getContext("2d")!==null}catch{}function _(T,b){return p?new OffscreenCanvas(T,b):Io("canvas")}function g(T,b,O){let H=1,Y=Nt(T);if((Y.width>O||Y.height>O)&&(H=O/Math.max(Y.width,Y.height)),H<1)if(typeof HTMLImageElement<"u"&&T instanceof HTMLImageElement||typeof HTMLCanvasElement<"u"&&T instanceof HTMLCanvasElement||typeof ImageBitmap<"u"&&T instanceof ImageBitmap||typeof VideoFrame<"u"&&T instanceof VideoFrame){let $=Math.floor(H*Y.width),Ee=Math.floor(H*Y.height);d===void 0&&(d=_($,Ee));let re=b?_($,Ee):d;return re.width=$,re.height=Ee,re.getContext("2d").drawImage(T,0,0,$,Ee),console.warn("THREE.WebGLRenderer: Texture has been resized from ("+Y.width+"x"+Y.height+") to ("+$+"x"+Ee+")."),re}else return"data"in T&&console.warn("THREE.WebGLRenderer: Image in DataTexture is too big ("+Y.width+"x"+Y.height+")."),T;return T}function m(T){return T.generateMipmaps}function h(T){n.generateMipmap(T)}function y(T){return T.isWebGLCubeRenderTarget?n.TEXTURE_CUBE_MAP:T.isWebGL3DRenderTarget?n.TEXTURE_3D:T.isWebGLArrayRenderTarget||T.isCompressedArrayTexture?n.TEXTURE_2D_ARRAY:n.TEXTURE_2D}function x(T,b,O,H,Y=!1){if(T!==null){if(n[T]!==void 0)return n[T];console.warn("THREE.WebGLRenderer: Attempt to use non-existing WebGL internal format '"+T+"'")}let $=b;if(b===n.RED&&(O===n.FLOAT&&($=n.R32F),O===n.HALF_FLOAT&&($=n.R16F),O===n.UNSIGNED_BYTE&&($=n.R8)),b===n.RED_INTEGER&&(O===n.UNSIGNED_BYTE&&($=n.R8UI),O===n.UNSIGNED_SHORT&&($=n.R16UI),O===n.UNSIGNED_INT&&($=n.R32UI),O===n.BYTE&&($=n.R8I),O===n.SHORT&&($=n.R16I),O===n.INT&&($=n.R32I)),b===n.RG&&(O===n.FLOAT&&($=n.RG32F),O===n.HALF_FLOAT&&($=n.RG16F),O===n.UNSIGNED_BYTE&&($=n.RG8)),b===n.RG_INTEGER&&(O===n.UNSIGNED_BYTE&&($=n.RG8UI),O===n.UNSIGNED_SHORT&&($=n.RG16UI),O===n.UNSIGNED_INT&&($=n.RG32UI),O===n.BYTE&&($=n.RG8I),O===n.SHORT&&($=n.RG16I),O===n.INT&&($=n.RG32I)),b===n.RGB_INTEGER&&(O===n.UNSIGNED_BYTE&&($=n.RGB8UI),O===n.UNSIGNED_SHORT&&($=n.RGB16UI),O===n.UNSIGNED_INT&&($=n.RGB32UI),O===n.BYTE&&($=n.RGB8I),O===n.SHORT&&($=n.RGB16I),O===n.INT&&($=n.RGB32I)),b===n.RGBA_INTEGER&&(O===n.UNSIGNED_BYTE&&($=n.RGBA8UI),O===n.UNSIGNED_SHORT&&($=n.RGBA16UI),O===n.UNSIGNED_INT&&($=n.RGBA32UI),O===n.BYTE&&($=n.RGBA8I),O===n.SHORT&&($=n.RGBA16I),O===n.INT&&($=n.RGBA32I)),b===n.RGB&&(O===n.UNSIGNED_INT_5_9_9_9_REV&&($=n.RGB9_E5),O===n.UNSIGNED_INT_10F_11F_11F_REV&&($=n.R11F_G11F_B10F)),b===n.RGBA){let Ee=Y?Co:rt.getTransfer(H);O===n.FLOAT&&($=n.RGBA32F),O===n.HALF_FLOAT&&($=n.RGBA16F),O===n.UNSIGNED_BYTE&&($=Ee===ht?n.SRGB8_ALPHA8:n.RGBA8),O===n.UNSIGNED_SHORT_4_4_4_4&&($=n.RGBA4),O===n.UNSIGNED_SHORT_5_5_5_1&&($=n.RGB5_A1)}return($===n.R16F||$===n.R32F||$===n.RG16F||$===n.RG32F||$===n.RGBA16F||$===n.RGBA32F)&&e.get("EXT_color_buffer_float"),$}function v(T,b){let O;return T?b===null||b===lr||b===zs?O=n.DEPTH24_STENCIL8:b===ti?O=n.DEPTH32F_STENCIL8:b===ks&&(O=n.DEPTH24_STENCIL8,console.warn("DepthTexture: 16 bit depth attachment is not supported with stencil. Using 24-bit attachment.")):b===null||b===lr||b===zs?O=n.DEPTH_COMPONENT24:b===ti?O=n.DEPTH_COMPONENT32F:b===ks&&(O=n.DEPTH_COMPONENT16),O}function w(T,b){return m(T)===!0||T.isFramebufferTexture&&T.minFilter!==_n&&T.minFilter!==Qn?Math.log2(Math.max(b.width,b.height))+1:T.mipmaps!==void 0&&T.mipmaps.length>0?T.mipmaps.length:T.isCompressedTexture&&Array.isArray(T.image)?b.mipmaps.length:1}function A(T){let b=T.target;b.removeEventListener("dispose",A),N(b),b.isVideoTexture&&u.delete(b)}function C(T){let b=T.target;b.removeEventListener("dispose",C),E(b)}function N(T){let b=i.get(T);if(b.__webglInit===void 0)return;let O=T.source,H=f.get(O);if(H){let Y=H[b.__cacheKey];Y.usedTimes--,Y.usedTimes===0&&S(T),Object.keys(H).length===0&&f.delete(O)}i.remove(T)}function S(T){let b=i.get(T);n.deleteTexture(b.__webglTexture);let O=T.source,H=f.get(O);delete H[b.__cacheKey],o.memory.textures--}function E(T){let b=i.get(T);if(T.depthTexture&&(T.depthTexture.dispose(),i.remove(T.depthTexture)),T.isWebGLCubeRenderTarget)for(let H=0;H<6;H++){if(Array.isArray(b.__webglFramebuffer[H]))for(let Y=0;Y<b.__webglFramebuffer[H].length;Y++)n.deleteFramebuffer(b.__webglFramebuffer[H][Y]);else n.deleteFramebuffer(b.__webglFramebuffer[H]);b.__webglDepthbuffer&&n.deleteRenderbuffer(b.__webglDepthbuffer[H])}else{if(Array.isArray(b.__webglFramebuffer))for(let H=0;H<b.__webglFramebuffer.length;H++)n.deleteFramebuffer(b.__webglFramebuffer[H]);else n.deleteFramebuffer(b.__webglFramebuffer);if(b.__webglDepthbuffer&&n.deleteRenderbuffer(b.__webglDepthbuffer),b.__webglMultisampledFramebuffer&&n.deleteFramebuffer(b.__webglMultisampledFramebuffer),b.__webglColorRenderbuffer)for(let H=0;H<b.__webglColorRenderbuffer.length;H++)b.__webglColorRenderbuffer[H]&&n.deleteRenderbuffer(b.__webglColorRenderbuffer[H]);b.__webglDepthRenderbuffer&&n.deleteRenderbuffer(b.__webglDepthRenderbuffer)}let O=T.textures;for(let H=0,Y=O.length;H<Y;H++){let $=i.get(O[H]);$.__webglTexture&&(n.deleteTexture($.__webglTexture),o.memory.textures--),i.remove(O[H])}i.remove(T)}let P=0;function F(){P=0}function z(){let T=P;return T>=r.maxTextures&&console.warn("THREE.WebGLTextures: Trying to use "+T+" texture units while this GPU supports only "+r.maxTextures),P+=1,T}function G(T){let b=[];return b.push(T.wrapS),b.push(T.wrapT),b.push(T.wrapR||0),b.push(T.magFilter),b.push(T.minFilter),b.push(T.anisotropy),b.push(T.internalFormat),b.push(T.format),b.push(T.type),b.push(T.generateMipmaps),b.push(T.premultiplyAlpha),b.push(T.flipY),b.push(T.unpackAlignment),b.push(T.colorSpace),b.join()}function j(T,b){let O=i.get(T);if(T.isVideoTexture&&Ge(T),T.isRenderTargetTexture===!1&&T.isExternalTexture!==!0&&T.version>0&&O.__version!==T.version){let H=T.image;if(H===null)console.warn("THREE.WebGLRenderer: Texture marked for update but no image data found.");else if(H.complete===!1)console.warn("THREE.WebGLRenderer: Texture marked for update but image is incomplete");else{q(O,T,b);return}}else T.isExternalTexture&&(O.__webglTexture=T.sourceTexture?T.sourceTexture:null);t.bindTexture(n.TEXTURE_2D,O.__webglTexture,n.TEXTURE0+b)}function W(T,b){let O=i.get(T);if(T.isRenderTargetTexture===!1&&T.version>0&&O.__version!==T.version){q(O,T,b);return}t.bindTexture(n.TEXTURE_2D_ARRAY,O.__webglTexture,n.TEXTURE0+b)}function ie(T,b){let O=i.get(T);if(T.isRenderTargetTexture===!1&&T.version>0&&O.__version!==T.version){q(O,T,b);return}t.bindTexture(n.TEXTURE_3D,O.__webglTexture,n.TEXTURE0+b)}function V(T,b){let O=i.get(T);if(T.version>0&&O.__version!==T.version){Z(O,T,b);return}t.bindTexture(n.TEXTURE_CUBE_MAP,O.__webglTexture,n.TEXTURE0+b)}let ae={[Rc]:n.REPEAT,[tr]:n.CLAMP_TO_EDGE,[Cc]:n.MIRRORED_REPEAT},he={[_n]:n.NEAREST,[Qm]:n.NEAREST_MIPMAP_NEAREST,[ea]:n.NEAREST_MIPMAP_LINEAR,[Qn]:n.LINEAR,[ul]:n.LINEAR_MIPMAP_NEAREST,[cr]:n.LINEAR_MIPMAP_LINEAR},Te={[rg]:n.NEVER,[ug]:n.ALWAYS,[sg]:n.LESS,[Wh]:n.LEQUAL,[og]:n.EQUAL,[lg]:n.GEQUAL,[ag]:n.GREATER,[cg]:n.NOTEQUAL};function Ke(T,b){if(b.type===ti&&e.has("OES_texture_float_linear")===!1&&(b.magFilter===Qn||b.magFilter===ul||b.magFilter===ea||b.magFilter===cr||b.minFilter===Qn||b.minFilter===ul||b.minFilter===ea||b.minFilter===cr)&&console.warn("THREE.WebGLRenderer: Unable to use linear filtering with floating point textures. OES_texture_float_linear not supported on this device."),n.texParameteri(T,n.TEXTURE_WRAP_S,ae[b.wrapS]),n.texParameteri(T,n.TEXTURE_WRAP_T,ae[b.wrapT]),(T===n.TEXTURE_3D||T===n.TEXTURE_2D_ARRAY)&&n.texParameteri(T,n.TEXTURE_WRAP_R,ae[b.wrapR]),n.texParameteri(T,n.TEXTURE_MAG_FILTER,he[b.magFilter]),n.texParameteri(T,n.TEXTURE_MIN_FILTER,he[b.minFilter]),b.compareFunction&&(n.texParameteri(T,n.TEXTURE_COMPARE_MODE,n.COMPARE_REF_TO_TEXTURE),n.texParameteri(T,n.TEXTURE_COMPARE_FUNC,Te[b.compareFunction])),e.has("EXT_texture_filter_anisotropic")===!0){if(b.magFilter===_n||b.minFilter!==ea&&b.minFilter!==cr||b.type===ti&&e.has("OES_texture_float_linear")===!1)return;if(b.anisotropy>1||i.get(b).__currentAnisotropy){let O=e.get("EXT_texture_filter_anisotropic");n.texParameterf(T,O.TEXTURE_MAX_ANISOTROPY_EXT,Math.min(b.anisotropy,r.getMaxAnisotropy())),i.get(b).__currentAnisotropy=b.anisotropy}}}function yt(T,b){let O=!1;T.__webglInit===void 0&&(T.__webglInit=!0,b.addEventListener("dispose",A));let H=b.source,Y=f.get(H);Y===void 0&&(Y={},f.set(H,Y));let $=G(b);if($!==T.__cacheKey){Y[$]===void 0&&(Y[$]={texture:n.createTexture(),usedTimes:0},o.memory.textures++,O=!0),Y[$].usedTimes++;let Ee=Y[T.__cacheKey];Ee!==void 0&&(Y[T.__cacheKey].usedTimes--,Ee.usedTimes===0&&S(b)),T.__cacheKey=$,T.__webglTexture=Y[$].texture}return O}function wt(T,b,O){return Math.floor(Math.floor(T/O)/b)}function at(T,b,O,H){let $=T.updateRanges;if($.length===0)t.texSubImage2D(n.TEXTURE_2D,0,0,0,b.width,b.height,O,H,b.data);else{$.sort((ee,ue)=>ee.start-ue.start);let Ee=0;for(let ee=1;ee<$.length;ee++){let ue=$[Ee],De=$[ee],Me=ue.start+ue.count,ce=wt(De.start,b.width,4),$e=wt(ue.start,b.width,4);De.start<=Me+1&&ce===$e&&wt(De.start+De.count-1,b.width,4)===ce?ue.count=Math.max(ue.count,De.start+De.count-ue.start):(++Ee,$[Ee]=De)}$.length=Ee+1;let re=n.getParameter(n.UNPACK_ROW_LENGTH),ve=n.getParameter(n.UNPACK_SKIP_PIXELS),Se=n.getParameter(n.UNPACK_SKIP_ROWS);n.pixelStorei(n.UNPACK_ROW_LENGTH,b.width);for(let ee=0,ue=$.length;ee<ue;ee++){let De=$[ee],Me=Math.floor(De.start/4),ce=Math.ceil(De.count/4),$e=Me%b.width,I=Math.floor(Me/b.width),te=ce,se=1;n.pixelStorei(n.UNPACK_SKIP_PIXELS,$e),n.pixelStorei(n.UNPACK_SKIP_ROWS,I),t.texSubImage2D(n.TEXTURE_2D,0,$e,I,te,se,O,H,b.data)}T.clearUpdateRanges(),n.pixelStorei(n.UNPACK_ROW_LENGTH,re),n.pixelStorei(n.UNPACK_SKIP_PIXELS,ve),n.pixelStorei(n.UNPACK_SKIP_ROWS,Se)}}function q(T,b,O){let H=n.TEXTURE_2D;(b.isDataArrayTexture||b.isCompressedArrayTexture)&&(H=n.TEXTURE_2D_ARRAY),b.isData3DTexture&&(H=n.TEXTURE_3D);let Y=yt(T,b),$=b.source;t.bindTexture(H,T.__webglTexture,n.TEXTURE0+O);let Ee=i.get($);if($.version!==Ee.__version||Y===!0){t.activeTexture(n.TEXTURE0+O);let re=rt.getPrimaries(rt.workingColorSpace),ve=b.colorSpace===ki?null:rt.getPrimaries(b.colorSpace),Se=b.colorSpace===ki||re===ve?n.NONE:n.BROWSER_DEFAULT_WEBGL;n.pixelStorei(n.UNPACK_FLIP_Y_WEBGL,b.flipY),n.pixelStorei(n.UNPACK_PREMULTIPLY_ALPHA_WEBGL,b.premultiplyAlpha),n.pixelStorei(n.UNPACK_ALIGNMENT,b.unpackAlignment),n.pixelStorei(n.UNPACK_COLORSPACE_CONVERSION_WEBGL,Se);let ee=g(b.image,!1,r.maxTextureSize);ee=Vt(b,ee);let ue=s.convert(b.format,b.colorSpace),De=s.convert(b.type),Me=x(b.internalFormat,ue,De,b.colorSpace,b.isVideoTexture);Ke(H,b);let ce,$e=b.mipmaps,I=b.isVideoTexture!==!0,te=Ee.__version===void 0||Y===!0,se=$.dataReady,fe=w(b,ee);if(b.isDepthTexture)Me=v(b.format===Vs,b.type),te&&(I?t.texStorage2D(n.TEXTURE_2D,1,Me,ee.width,ee.height):t.texImage2D(n.TEXTURE_2D,0,Me,ee.width,ee.height,0,ue,De,null));else if(b.isDataTexture)if($e.length>0){I&&te&&t.texStorage2D(n.TEXTURE_2D,fe,Me,$e[0].width,$e[0].height);for(let J=0,X=$e.length;J<X;J++)ce=$e[J],I?se&&t.texSubImage2D(n.TEXTURE_2D,J,0,0,ce.width,ce.height,ue,De,ce.data):t.texImage2D(n.TEXTURE_2D,J,Me,ce.width,ce.height,0,ue,De,ce.data);b.generateMipmaps=!1}else I?(te&&t.texStorage2D(n.TEXTURE_2D,fe,Me,ee.width,ee.height),se&&at(b,ee,ue,De)):t.texImage2D(n.TEXTURE_2D,0,Me,ee.width,ee.height,0,ue,De,ee.data);else if(b.isCompressedTexture)if(b.isCompressedArrayTexture){I&&te&&t.texStorage3D(n.TEXTURE_2D_ARRAY,fe,Me,$e[0].width,$e[0].height,ee.depth);for(let J=0,X=$e.length;J<X;J++)if(ce=$e[J],b.format!==Vn)if(ue!==null)if(I){if(se)if(b.layerUpdates.size>0){let ge=Jh(ce.width,ce.height,b.format,b.type);for(let ke of b.layerUpdates){let vt=ce.data.subarray(ke*ge/ce.data.BYTES_PER_ELEMENT,(ke+1)*ge/ce.data.BYTES_PER_ELEMENT);t.compressedTexSubImage3D(n.TEXTURE_2D_ARRAY,J,0,0,ke,ce.width,ce.height,1,ue,vt)}b.clearLayerUpdates()}else t.compressedTexSubImage3D(n.TEXTURE_2D_ARRAY,J,0,0,0,ce.width,ce.height,ee.depth,ue,ce.data)}else t.compressedTexImage3D(n.TEXTURE_2D_ARRAY,J,Me,ce.width,ce.height,ee.depth,0,ce.data,0,0);else console.warn("THREE.WebGLRenderer: Attempt to load unsupported compressed texture format in .uploadTexture()");else I?se&&t.texSubImage3D(n.TEXTURE_2D_ARRAY,J,0,0,0,ce.width,ce.height,ee.depth,ue,De,ce.data):t.texImage3D(n.TEXTURE_2D_ARRAY,J,Me,ce.width,ce.height,ee.depth,0,ue,De,ce.data)}else{I&&te&&t.texStorage2D(n.TEXTURE_2D,fe,Me,$e[0].width,$e[0].height);for(let J=0,X=$e.length;J<X;J++)ce=$e[J],b.format!==Vn?ue!==null?I?se&&t.compressedTexSubImage2D(n.TEXTURE_2D,J,0,0,ce.width,ce.height,ue,ce.data):t.compressedTexImage2D(n.TEXTURE_2D,J,Me,ce.width,ce.height,0,ce.data):console.warn("THREE.WebGLRenderer: Attempt to load unsupported compressed texture format in .uploadTexture()"):I?se&&t.texSubImage2D(n.TEXTURE_2D,J,0,0,ce.width,ce.height,ue,De,ce.data):t.texImage2D(n.TEXTURE_2D,J,Me,ce.width,ce.height,0,ue,De,ce.data)}else if(b.isDataArrayTexture)if(I){if(te&&t.texStorage3D(n.TEXTURE_2D_ARRAY,fe,Me,ee.width,ee.height,ee.depth),se)if(b.layerUpdates.size>0){let J=Jh(ee.width,ee.height,b.format,b.type);for(let X of b.layerUpdates){let ge=ee.data.subarray(X*J/ee.data.BYTES_PER_ELEMENT,(X+1)*J/ee.data.BYTES_PER_ELEMENT);t.texSubImage3D(n.TEXTURE_2D_ARRAY,0,0,0,X,ee.width,ee.height,1,ue,De,ge)}b.clearLayerUpdates()}else t.texSubImage3D(n.TEXTURE_2D_ARRAY,0,0,0,0,ee.width,ee.height,ee.depth,ue,De,ee.data)}else t.texImage3D(n.TEXTURE_2D_ARRAY,0,Me,ee.width,ee.height,ee.depth,0,ue,De,ee.data);else if(b.isData3DTexture)I?(te&&t.texStorage3D(n.TEXTURE_3D,fe,Me,ee.width,ee.height,ee.depth),se&&t.texSubImage3D(n.TEXTURE_3D,0,0,0,0,ee.width,ee.height,ee.depth,ue,De,ee.data)):t.texImage3D(n.TEXTURE_3D,0,Me,ee.width,ee.height,ee.depth,0,ue,De,ee.data);else if(b.isFramebufferTexture){if(te)if(I)t.texStorage2D(n.TEXTURE_2D,fe,Me,ee.width,ee.height);else{let J=ee.width,X=ee.height;for(let ge=0;ge<fe;ge++)t.texImage2D(n.TEXTURE_2D,ge,Me,J,X,0,ue,De,null),J>>=1,X>>=1}}else if($e.length>0){if(I&&te){let J=Nt($e[0]);t.texStorage2D(n.TEXTURE_2D,fe,Me,J.width,J.height)}for(let J=0,X=$e.length;J<X;J++)ce=$e[J],I?se&&t.texSubImage2D(n.TEXTURE_2D,J,0,0,ue,De,ce):t.texImage2D(n.TEXTURE_2D,J,Me,ue,De,ce);b.generateMipmaps=!1}else if(I){if(te){let J=Nt(ee);t.texStorage2D(n.TEXTURE_2D,fe,Me,J.width,J.height)}se&&t.texSubImage2D(n.TEXTURE_2D,0,0,0,ue,De,ee)}else t.texImage2D(n.TEXTURE_2D,0,Me,ue,De,ee);m(b)&&h(H),Ee.__version=$.version,b.onUpdate&&b.onUpdate(b)}T.__version=b.version}function Z(T,b,O){if(b.image.length!==6)return;let H=yt(T,b),Y=b.source;t.bindTexture(n.TEXTURE_CUBE_MAP,T.__webglTexture,n.TEXTURE0+O);let $=i.get(Y);if(Y.version!==$.__version||H===!0){t.activeTexture(n.TEXTURE0+O);let Ee=rt.getPrimaries(rt.workingColorSpace),re=b.colorSpace===ki?null:rt.getPrimaries(b.colorSpace),ve=b.colorSpace===ki||Ee===re?n.NONE:n.BROWSER_DEFAULT_WEBGL;n.pixelStorei(n.UNPACK_FLIP_Y_WEBGL,b.flipY),n.pixelStorei(n.UNPACK_PREMULTIPLY_ALPHA_WEBGL,b.premultiplyAlpha),n.pixelStorei(n.UNPACK_ALIGNMENT,b.unpackAlignment),n.pixelStorei(n.UNPACK_COLORSPACE_CONVERSION_WEBGL,ve);let Se=b.isCompressedTexture||b.image[0].isCompressedTexture,ee=b.image[0]&&b.image[0].isDataTexture,ue=[];for(let X=0;X<6;X++)!Se&&!ee?ue[X]=g(b.image[X],!0,r.maxCubemapSize):ue[X]=ee?b.image[X].image:b.image[X],ue[X]=Vt(b,ue[X]);let De=ue[0],Me=s.convert(b.format,b.colorSpace),ce=s.convert(b.type),$e=x(b.internalFormat,Me,ce,b.colorSpace),I=b.isVideoTexture!==!0,te=$.__version===void 0||H===!0,se=Y.dataReady,fe=w(b,De);Ke(n.TEXTURE_CUBE_MAP,b);let J;if(Se){I&&te&&t.texStorage2D(n.TEXTURE_CUBE_MAP,fe,$e,De.width,De.height);for(let X=0;X<6;X++){J=ue[X].mipmaps;for(let ge=0;ge<J.length;ge++){let ke=J[ge];b.format!==Vn?Me!==null?I?se&&t.compressedTexSubImage2D(n.TEXTURE_CUBE_MAP_POSITIVE_X+X,ge,0,0,ke.width,ke.height,Me,ke.data):t.compressedTexImage2D(n.TEXTURE_CUBE_MAP_POSITIVE_X+X,ge,$e,ke.width,ke.height,0,ke.data):console.warn("THREE.WebGLRenderer: Attempt to load unsupported compressed texture format in .setTextureCube()"):I?se&&t.texSubImage2D(n.TEXTURE_CUBE_MAP_POSITIVE_X+X,ge,0,0,ke.width,ke.height,Me,ce,ke.data):t.texImage2D(n.TEXTURE_CUBE_MAP_POSITIVE_X+X,ge,$e,ke.width,ke.height,0,Me,ce,ke.data)}}}else{if(J=b.mipmaps,I&&te){J.length>0&&fe++;let X=Nt(ue[0]);t.texStorage2D(n.TEXTURE_CUBE_MAP,fe,$e,X.width,X.height)}for(let X=0;X<6;X++)if(ee){I?se&&t.texSubImage2D(n.TEXTURE_CUBE_MAP_POSITIVE_X+X,0,0,0,ue[X].width,ue[X].height,Me,ce,ue[X].data):t.texImage2D(n.TEXTURE_CUBE_MAP_POSITIVE_X+X,0,$e,ue[X].width,ue[X].height,0,Me,ce,ue[X].data);for(let ge=0;ge<J.length;ge++){let vt=J[ge].image[X].image;I?se&&t.texSubImage2D(n.TEXTURE_CUBE_MAP_POSITIVE_X+X,ge+1,0,0,vt.width,vt.height,Me,ce,vt.data):t.texImage2D(n.TEXTURE_CUBE_MAP_POSITIVE_X+X,ge+1,$e,vt.width,vt.height,0,Me,ce,vt.data)}}else{I?se&&t.texSubImage2D(n.TEXTURE_CUBE_MAP_POSITIVE_X+X,0,0,0,Me,ce,ue[X]):t.texImage2D(n.TEXTURE_CUBE_MAP_POSITIVE_X+X,0,$e,Me,ce,ue[X]);for(let ge=0;ge<J.length;ge++){let ke=J[ge];I?se&&t.texSubImage2D(n.TEXTURE_CUBE_MAP_POSITIVE_X+X,ge+1,0,0,Me,ce,ke.image[X]):t.texImage2D(n.TEXTURE_CUBE_MAP_POSITIVE_X+X,ge+1,$e,Me,ce,ke.image[X])}}}m(b)&&h(n.TEXTURE_CUBE_MAP),$.__version=Y.version,b.onUpdate&&b.onUpdate(b)}T.__version=b.version}function pe(T,b,O,H,Y,$){let Ee=s.convert(O.format,O.colorSpace),re=s.convert(O.type),ve=x(O.internalFormat,Ee,re,O.colorSpace),Se=i.get(b),ee=i.get(O);if(ee.__renderTarget=b,!Se.__hasExternalTextures){let ue=Math.max(1,b.width>>$),De=Math.max(1,b.height>>$);Y===n.TEXTURE_3D||Y===n.TEXTURE_2D_ARRAY?t.texImage3D(Y,$,ve,ue,De,b.depth,0,Ee,re,null):t.texImage2D(Y,$,ve,ue,De,0,Ee,re,null)}t.bindFramebuffer(n.FRAMEBUFFER,T),ye(b)?a.framebufferTexture2DMultisampleEXT(n.FRAMEBUFFER,H,Y,ee.__webglTexture,0,At(b)):(Y===n.TEXTURE_2D||Y>=n.TEXTURE_CUBE_MAP_POSITIVE_X&&Y<=n.TEXTURE_CUBE_MAP_NEGATIVE_Z)&&n.framebufferTexture2D(n.FRAMEBUFFER,H,Y,ee.__webglTexture,$),t.bindFramebuffer(n.FRAMEBUFFER,null)}function Fe(T,b,O){if(n.bindRenderbuffer(n.RENDERBUFFER,T),b.depthBuffer){let H=b.depthTexture,Y=H&&H.isDepthTexture?H.type:null,$=v(b.stencilBuffer,Y),Ee=b.stencilBuffer?n.DEPTH_STENCIL_ATTACHMENT:n.DEPTH_ATTACHMENT,re=At(b);ye(b)?a.renderbufferStorageMultisampleEXT(n.RENDERBUFFER,re,$,b.width,b.height):O?n.renderbufferStorageMultisample(n.RENDERBUFFER,re,$,b.width,b.height):n.renderbufferStorage(n.RENDERBUFFER,$,b.width,b.height),n.framebufferRenderbuffer(n.FRAMEBUFFER,Ee,n.RENDERBUFFER,T)}else{let H=b.textures;for(let Y=0;Y<H.length;Y++){let $=H[Y],Ee=s.convert($.format,$.colorSpace),re=s.convert($.type),ve=x($.internalFormat,Ee,re,$.colorSpace),Se=At(b);O&&ye(b)===!1?n.renderbufferStorageMultisample(n.RENDERBUFFER,Se,ve,b.width,b.height):ye(b)?a.renderbufferStorageMultisampleEXT(n.RENDERBUFFER,Se,ve,b.width,b.height):n.renderbufferStorage(n.RENDERBUFFER,ve,b.width,b.height)}}n.bindRenderbuffer(n.RENDERBUFFER,null)}function we(T,b){if(b&&b.isWebGLCubeRenderTarget)throw new Error("Depth Texture with cube render targets is not supported");if(t.bindFramebuffer(n.FRAMEBUFFER,T),!(b.depthTexture&&b.depthTexture.isDepthTexture))throw new Error("renderTarget.depthTexture must be an instance of THREE.DepthTexture");let H=i.get(b.depthTexture);H.__renderTarget=b,(!H.__webglTexture||b.depthTexture.image.width!==b.width||b.depthTexture.image.height!==b.height)&&(b.depthTexture.image.width=b.width,b.depthTexture.image.height=b.height,b.depthTexture.needsUpdate=!0),j(b.depthTexture,0);let Y=H.__webglTexture,$=At(b);if(b.depthTexture.format===Cs)ye(b)?a.framebufferTexture2DMultisampleEXT(n.FRAMEBUFFER,n.DEPTH_ATTACHMENT,n.TEXTURE_2D,Y,0,$):n.framebufferTexture2D(n.FRAMEBUFFER,n.DEPTH_ATTACHMENT,n.TEXTURE_2D,Y,0);else if(b.depthTexture.format===Vs)ye(b)?a.framebufferTexture2DMultisampleEXT(n.FRAMEBUFFER,n.DEPTH_STENCIL_ATTACHMENT,n.TEXTURE_2D,Y,0,$):n.framebufferTexture2D(n.FRAMEBUFFER,n.DEPTH_STENCIL_ATTACHMENT,n.TEXTURE_2D,Y,0);else throw new Error("Unknown depthTexture format")}function nt(T){let b=i.get(T),O=T.isWebGLCubeRenderTarget===!0;if(b.__boundDepthTexture!==T.depthTexture){let H=T.depthTexture;if(b.__depthDisposeCallback&&b.__depthDisposeCallback(),H){let Y=()=>{delete b.__boundDepthTexture,delete b.__depthDisposeCallback,H.removeEventListener("dispose",Y)};H.addEventListener("dispose",Y),b.__depthDisposeCallback=Y}b.__boundDepthTexture=H}if(T.depthTexture&&!b.__autoAllocateDepthBuffer){if(O)throw new Error("target.depthTexture not supported in Cube render targets");let H=T.texture.mipmaps;H&&H.length>0?we(b.__webglFramebuffer[0],T):we(b.__webglFramebuffer,T)}else if(O){b.__webglDepthbuffer=[];for(let H=0;H<6;H++)if(t.bindFramebuffer(n.FRAMEBUFFER,b.__webglFramebuffer[H]),b.__webglDepthbuffer[H]===void 0)b.__webglDepthbuffer[H]=n.createRenderbuffer(),Fe(b.__webglDepthbuffer[H],T,!1);else{let Y=T.stencilBuffer?n.DEPTH_STENCIL_ATTACHMENT:n.DEPTH_ATTACHMENT,$=b.__webglDepthbuffer[H];n.bindRenderbuffer(n.RENDERBUFFER,$),n.framebufferRenderbuffer(n.FRAMEBUFFER,Y,n.RENDERBUFFER,$)}}else{let H=T.texture.mipmaps;if(H&&H.length>0?t.bindFramebuffer(n.FRAMEBUFFER,b.__webglFramebuffer[0]):t.bindFramebuffer(n.FRAMEBUFFER,b.__webglFramebuffer),b.__webglDepthbuffer===void 0)b.__webglDepthbuffer=n.createRenderbuffer(),Fe(b.__webglDepthbuffer,T,!1);else{let Y=T.stencilBuffer?n.DEPTH_STENCIL_ATTACHMENT:n.DEPTH_ATTACHMENT,$=b.__webglDepthbuffer;n.bindRenderbuffer(n.RENDERBUFFER,$),n.framebufferRenderbuffer(n.FRAMEBUFFER,Y,n.RENDERBUFFER,$)}}t.bindFramebuffer(n.FRAMEBUFFER,null)}function Zt(T,b,O){let H=i.get(T);b!==void 0&&pe(H.__webglFramebuffer,T,T.texture,n.COLOR_ATTACHMENT0,n.TEXTURE_2D,0),O!==void 0&&nt(T)}function R(T){let b=T.texture,O=i.get(T),H=i.get(b);T.addEventListener("dispose",C);let Y=T.textures,$=T.isWebGLCubeRenderTarget===!0,Ee=Y.length>1;if(Ee||(H.__webglTexture===void 0&&(H.__webglTexture=n.createTexture()),H.__version=b.version,o.memory.textures++),$){O.__webglFramebuffer=[];for(let re=0;re<6;re++)if(b.mipmaps&&b.mipmaps.length>0){O.__webglFramebuffer[re]=[];for(let ve=0;ve<b.mipmaps.length;ve++)O.__webglFramebuffer[re][ve]=n.createFramebuffer()}else O.__webglFramebuffer[re]=n.createFramebuffer()}else{if(b.mipmaps&&b.mipmaps.length>0){O.__webglFramebuffer=[];for(let re=0;re<b.mipmaps.length;re++)O.__webglFramebuffer[re]=n.createFramebuffer()}else O.__webglFramebuffer=n.createFramebuffer();if(Ee)for(let re=0,ve=Y.length;re<ve;re++){let Se=i.get(Y[re]);Se.__webglTexture===void 0&&(Se.__webglTexture=n.createTexture(),o.memory.textures++)}if(T.samples>0&&ye(T)===!1){O.__webglMultisampledFramebuffer=n.createFramebuffer(),O.__webglColorRenderbuffer=[],t.bindFramebuffer(n.FRAMEBUFFER,O.__webglMultisampledFramebuffer);for(let re=0;re<Y.length;re++){let ve=Y[re];O.__webglColorRenderbuffer[re]=n.createRenderbuffer(),n.bindRenderbuffer(n.RENDERBUFFER,O.__webglColorRenderbuffer[re]);let Se=s.convert(ve.format,ve.colorSpace),ee=s.convert(ve.type),ue=x(ve.internalFormat,Se,ee,ve.colorSpace,T.isXRRenderTarget===!0),De=At(T);n.renderbufferStorageMultisample(n.RENDERBUFFER,De,ue,T.width,T.height),n.framebufferRenderbuffer(n.FRAMEBUFFER,n.COLOR_ATTACHMENT0+re,n.RENDERBUFFER,O.__webglColorRenderbuffer[re])}n.bindRenderbuffer(n.RENDERBUFFER,null),T.depthBuffer&&(O.__webglDepthRenderbuffer=n.createRenderbuffer(),Fe(O.__webglDepthRenderbuffer,T,!0)),t.bindFramebuffer(n.FRAMEBUFFER,null)}}if($){t.bindTexture(n.TEXTURE_CUBE_MAP,H.__webglTexture),Ke(n.TEXTURE_CUBE_MAP,b);for(let re=0;re<6;re++)if(b.mipmaps&&b.mipmaps.length>0)for(let ve=0;ve<b.mipmaps.length;ve++)pe(O.__webglFramebuffer[re][ve],T,b,n.COLOR_ATTACHMENT0,n.TEXTURE_CUBE_MAP_POSITIVE_X+re,ve);else pe(O.__webglFramebuffer[re],T,b,n.COLOR_ATTACHMENT0,n.TEXTURE_CUBE_MAP_POSITIVE_X+re,0);m(b)&&h(n.TEXTURE_CUBE_MAP),t.unbindTexture()}else if(Ee){for(let re=0,ve=Y.length;re<ve;re++){let Se=Y[re],ee=i.get(Se),ue=n.TEXTURE_2D;(T.isWebGL3DRenderTarget||T.isWebGLArrayRenderTarget)&&(ue=T.isWebGL3DRenderTarget?n.TEXTURE_3D:n.TEXTURE_2D_ARRAY),t.bindTexture(ue,ee.__webglTexture),Ke(ue,Se),pe(O.__webglFramebuffer,T,Se,n.COLOR_ATTACHMENT0+re,ue,0),m(Se)&&h(ue)}t.unbindTexture()}else{let re=n.TEXTURE_2D;if((T.isWebGL3DRenderTarget||T.isWebGLArrayRenderTarget)&&(re=T.isWebGL3DRenderTarget?n.TEXTURE_3D:n.TEXTURE_2D_ARRAY),t.bindTexture(re,H.__webglTexture),Ke(re,b),b.mipmaps&&b.mipmaps.length>0)for(let ve=0;ve<b.mipmaps.length;ve++)pe(O.__webglFramebuffer[ve],T,b,n.COLOR_ATTACHMENT0,re,ve);else pe(O.__webglFramebuffer,T,b,n.COLOR_ATTACHMENT0,re,0);m(b)&&h(re),t.unbindTexture()}T.depthBuffer&&nt(T)}function Tt(T){let b=T.textures;for(let O=0,H=b.length;O<H;O++){let Y=b[O];if(m(Y)){let $=y(T),Ee=i.get(Y).__webglTexture;t.bindTexture($,Ee),h($),t.unbindTexture()}}}let Be=[],Ne=[];function _e(T){if(T.samples>0){if(ye(T)===!1){let b=T.textures,O=T.width,H=T.height,Y=n.COLOR_BUFFER_BIT,$=T.stencilBuffer?n.DEPTH_STENCIL_ATTACHMENT:n.DEPTH_ATTACHMENT,Ee=i.get(T),re=b.length>1;if(re)for(let Se=0;Se<b.length;Se++)t.bindFramebuffer(n.FRAMEBUFFER,Ee.__webglMultisampledFramebuffer),n.framebufferRenderbuffer(n.FRAMEBUFFER,n.COLOR_ATTACHMENT0+Se,n.RENDERBUFFER,null),t.bindFramebuffer(n.FRAMEBUFFER,Ee.__webglFramebuffer),n.framebufferTexture2D(n.DRAW_FRAMEBUFFER,n.COLOR_ATTACHMENT0+Se,n.TEXTURE_2D,null,0);t.bindFramebuffer(n.READ_FRAMEBUFFER,Ee.__webglMultisampledFramebuffer);let ve=T.texture.mipmaps;ve&&ve.length>0?t.bindFramebuffer(n.DRAW_FRAMEBUFFER,Ee.__webglFramebuffer[0]):t.bindFramebuffer(n.DRAW_FRAMEBUFFER,Ee.__webglFramebuffer);for(let Se=0;Se<b.length;Se++){if(T.resolveDepthBuffer&&(T.depthBuffer&&(Y|=n.DEPTH_BUFFER_BIT),T.stencilBuffer&&T.resolveStencilBuffer&&(Y|=n.STENCIL_BUFFER_BIT)),re){n.framebufferRenderbuffer(n.READ_FRAMEBUFFER,n.COLOR_ATTACHMENT0,n.RENDERBUFFER,Ee.__webglColorRenderbuffer[Se]);let ee=i.get(b[Se]).__webglTexture;n.framebufferTexture2D(n.DRAW_FRAMEBUFFER,n.COLOR_ATTACHMENT0,n.TEXTURE_2D,ee,0)}n.blitFramebuffer(0,0,O,H,0,0,O,H,Y,n.NEAREST),c===!0&&(Be.length=0,Ne.length=0,Be.push(n.COLOR_ATTACHMENT0+Se),T.depthBuffer&&T.resolveDepthBuffer===!1&&(Be.push($),Ne.push($),n.invalidateFramebuffer(n.DRAW_FRAMEBUFFER,Ne)),n.invalidateFramebuffer(n.READ_FRAMEBUFFER,Be))}if(t.bindFramebuffer(n.READ_FRAMEBUFFER,null),t.bindFramebuffer(n.DRAW_FRAMEBUFFER,null),re)for(let Se=0;Se<b.length;Se++){t.bindFramebuffer(n.FRAMEBUFFER,Ee.__webglMultisampledFramebuffer),n.framebufferRenderbuffer(n.FRAMEBUFFER,n.COLOR_ATTACHMENT0+Se,n.RENDERBUFFER,Ee.__webglColorRenderbuffer[Se]);let ee=i.get(b[Se]).__webglTexture;t.bindFramebuffer(n.FRAMEBUFFER,Ee.__webglFramebuffer),n.framebufferTexture2D(n.DRAW_FRAMEBUFFER,n.COLOR_ATTACHMENT0+Se,n.TEXTURE_2D,ee,0)}t.bindFramebuffer(n.DRAW_FRAMEBUFFER,Ee.__webglMultisampledFramebuffer)}else if(T.depthBuffer&&T.resolveDepthBuffer===!1&&c){let b=T.stencilBuffer?n.DEPTH_STENCIL_ATTACHMENT:n.DEPTH_ATTACHMENT;n.invalidateFramebuffer(n.DRAW_FRAMEBUFFER,[b])}}}function At(T){return Math.min(r.maxSamples,T.samples)}function ye(T){let b=i.get(T);return T.samples>0&&e.has("WEBGL_multisampled_render_to_texture")===!0&&b.__useRenderToTexture!==!1}function Ge(T){let b=o.render.frame;u.get(T)!==b&&(u.set(T,b),T.update())}function Vt(T,b){let O=T.colorSpace,H=T.format,Y=T.type;return T.isCompressedTexture===!0||T.isVideoTexture===!0||O!==Ur&&O!==ki&&(rt.getTransfer(O)===ht?(H!==Vn||Y!==gi)&&console.warn("THREE.WebGLTextures: sRGB encoded textures have to use RGBAFormat and UnsignedByteType."):console.error("THREE.WebGLTextures: Unsupported texture color space:",O)),b}function Nt(T){return typeof HTMLImageElement<"u"&&T instanceof HTMLImageElement?(l.width=T.naturalWidth||T.width,l.height=T.naturalHeight||T.height):typeof VideoFrame<"u"&&T instanceof VideoFrame?(l.width=T.displayWidth,l.height=T.displayHeight):(l.width=T.width,l.height=T.height),l}this.allocateTextureUnit=z,this.resetTextureUnits=F,this.setTexture2D=j,this.setTexture2DArray=W,this.setTexture3D=ie,this.setTextureCube=V,this.rebindTextures=Zt,this.setupRenderTarget=R,this.updateRenderTargetMipmap=Tt,this.updateMultisampleRenderTarget=_e,this.setupDepthRenderbuffer=nt,this.setupFrameBufferTexture=pe,this.useMultisampledRTT=ye}function Iw(n,e){function t(i,r=ki){let s,o=rt.getTransfer(r);if(i===gi)return n.UNSIGNED_BYTE;if(i===dl)return n.UNSIGNED_SHORT_4_4_4_4;if(i===fl)return n.UNSIGNED_SHORT_5_5_5_1;if(i===zh)return n.UNSIGNED_INT_5_9_9_9_REV;if(i===Vh)return n.UNSIGNED_INT_10F_11F_11F_REV;if(i===kh)return n.BYTE;if(i===Bh)return n.SHORT;if(i===ks)return n.UNSIGNED_SHORT;if(i===hl)return n.INT;if(i===lr)return n.UNSIGNED_INT;if(i===ti)return n.FLOAT;if(i===Bs)return n.HALF_FLOAT;if(i===$h)return n.ALPHA;if(i===Hh)return n.RGB;if(i===Vn)return n.RGBA;if(i===Cs)return n.DEPTH_COMPONENT;if(i===Vs)return n.DEPTH_STENCIL;if(i===pl)return n.RED;if(i===ml)return n.RED_INTEGER;if(i===Gh)return n.RG;if(i===gl)return n.RG_INTEGER;if(i===_l)return n.RGBA_INTEGER;if(i===ta||i===na||i===ia||i===ra)if(o===ht)if(s=e.get("WEBGL_compressed_texture_s3tc_srgb"),s!==null){if(i===ta)return s.COMPRESSED_SRGB_S3TC_DXT1_EXT;if(i===na)return s.COMPRESSED_SRGB_ALPHA_S3TC_DXT1_EXT;if(i===ia)return s.COMPRESSED_SRGB_ALPHA_S3TC_DXT3_EXT;if(i===ra)return s.COMPRESSED_SRGB_ALPHA_S3TC_DXT5_EXT}else return null;else if(s=e.get("WEBGL_compressed_texture_s3tc"),s!==null){if(i===ta)return s.COMPRESSED_RGB_S3TC_DXT1_EXT;if(i===na)return s.COMPRESSED_RGBA_S3TC_DXT1_EXT;if(i===ia)return s.COMPRESSED_RGBA_S3TC_DXT3_EXT;if(i===ra)return s.COMPRESSED_RGBA_S3TC_DXT5_EXT}else return null;if(i===yl||i===vl||i===xl||i===bl)if(s=e.get("WEBGL_compressed_texture_pvrtc"),s!==null){if(i===yl)return s.COMPRESSED_RGB_PVRTC_4BPPV1_IMG;if(i===vl)return s.COMPRESSED_RGB_PVRTC_2BPPV1_IMG;if(i===xl)return s.COMPRESSED_RGBA_PVRTC_4BPPV1_IMG;if(i===bl)return s.COMPRESSED_RGBA_PVRTC_2BPPV1_IMG}else return null;if(i===Sl||i===Ml||i===El)if(s=e.get("WEBGL_compressed_texture_etc"),s!==null){if(i===Sl||i===Ml)return o===ht?s.COMPRESSED_SRGB8_ETC2:s.COMPRESSED_RGB8_ETC2;if(i===El)return o===ht?s.COMPRESSED_SRGB8_ALPHA8_ETC2_EAC:s.COMPRESSED_RGBA8_ETC2_EAC}else return null;if(i===wl||i===Tl||i===Al||i===Rl||i===Cl||i===Pl||i===Il||i===Dl||i===Nl||i===Ll||i===Ul||i===Ol||i===Fl||i===kl)if(s=e.get("WEBGL_compressed_texture_astc"),s!==null){if(i===wl)return o===ht?s.COMPRESSED_SRGB8_ALPHA8_ASTC_4x4_KHR:s.COMPRESSED_RGBA_ASTC_4x4_KHR;if(i===Tl)return o===ht?s.COMPRESSED_SRGB8_ALPHA8_ASTC_5x4_KHR:s.COMPRESSED_RGBA_ASTC_5x4_KHR;if(i===Al)return o===ht?s.COMPRESSED_SRGB8_ALPHA8_ASTC_5x5_KHR:s.COMPRESSED_RGBA_ASTC_5x5_KHR;if(i===Rl)return o===ht?s.COMPRESSED_SRGB8_ALPHA8_ASTC_6x5_KHR:s.COMPRESSED_RGBA_ASTC_6x5_KHR;if(i===Cl)return o===ht?s.COMPRESSED_SRGB8_ALPHA8_ASTC_6x6_KHR:s.COMPRESSED_RGBA_ASTC_6x6_KHR;if(i===Pl)return o===ht?s.COMPRESSED_SRGB8_ALPHA8_ASTC_8x5_KHR:s.COMPRESSED_RGBA_ASTC_8x5_KHR;if(i===Il)return o===ht?s.COMPRESSED_SRGB8_ALPHA8_ASTC_8x6_KHR:s.COMPRESSED_RGBA_ASTC_8x6_KHR;if(i===Dl)return o===ht?s.COMPRESSED_SRGB8_ALPHA8_ASTC_8x8_KHR:s.COMPRESSED_RGBA_ASTC_8x8_KHR;if(i===Nl)return o===ht?s.COMPRESSED_SRGB8_ALPHA8_ASTC_10x5_KHR:s.COMPRESSED_RGBA_ASTC_10x5_KHR;if(i===Ll)return o===ht?s.COMPRESSED_SRGB8_ALPHA8_ASTC_10x6_KHR:s.COMPRESSED_RGBA_ASTC_10x6_KHR;if(i===Ul)return o===ht?s.COMPRESSED_SRGB8_ALPHA8_ASTC_10x8_KHR:s.COMPRESSED_RGBA_ASTC_10x8_KHR;if(i===Ol)return o===ht?s.COMPRESSED_SRGB8_ALPHA8_ASTC_10x10_KHR:s.COMPRESSED_RGBA_ASTC_10x10_KHR;if(i===Fl)return o===ht?s.COMPRESSED_SRGB8_ALPHA8_ASTC_12x10_KHR:s.COMPRESSED_RGBA_ASTC_12x10_KHR;if(i===kl)return o===ht?s.COMPRESSED_SRGB8_ALPHA8_ASTC_12x12_KHR:s.COMPRESSED_RGBA_ASTC_12x12_KHR}else return null;if(i===Bl||i===zl||i===Vl)if(s=e.get("EXT_texture_compression_bptc"),s!==null){if(i===Bl)return o===ht?s.COMPRESSED_SRGB_ALPHA_BPTC_UNORM_EXT:s.COMPRESSED_RGBA_BPTC_UNORM_EXT;if(i===zl)return s.COMPRESSED_RGB_BPTC_SIGNED_FLOAT_EXT;if(i===Vl)return s.COMPRESSED_RGB_BPTC_UNSIGNED_FLOAT_EXT}else return null;if(i===$l||i===Hl||i===Gl||i===Wl)if(s=e.get("EXT_texture_compression_rgtc"),s!==null){if(i===$l)return s.COMPRESSED_RED_RGTC1_EXT;if(i===Hl)return s.COMPRESSED_SIGNED_RED_RGTC1_EXT;if(i===Gl)return s.COMPRESSED_RED_GREEN_RGTC2_EXT;if(i===Wl)return s.COMPRESSED_SIGNED_RED_GREEN_RGTC2_EXT}else return null;return i===zs?n.UNSIGNED_INT_24_8:n[i]!==void 0?n[i]:null}return{convert:t}}var Dw=`
void main() {

	gl_Position = vec4( position, 1.0 );

}`,Nw=`
uniform sampler2DArray depthColor;
uniform float depthWidth;
uniform float depthHeight;

void main() {

	vec2 coord = vec2( gl_FragCoord.x / depthWidth, gl_FragCoord.y / depthHeight );

	if ( coord.x >= 1.0 ) {

		gl_FragDepth = texture( depthColor, vec3( coord.x - 1.0, coord.y, 1 ) ).r;

	} else {

		gl_FragDepth = texture( depthColor, vec3( coord.x, coord.y, 0 ) ).r;

	}

}`,hd=class{constructor(){this.texture=null,this.mesh=null,this.depthNear=0,this.depthFar=0}init(e,t){if(this.texture===null){let i=new qo(e.texture);(e.depthNear!==t.depthNear||e.depthFar!==t.depthFar)&&(this.depthNear=e.depthNear,this.depthFar=e.depthFar),this.texture=i}}getMesh(e){if(this.texture!==null&&this.mesh===null){let t=e.cameras[0].viewport,i=new ei({vertexShader:Dw,fragmentShader:Nw,uniforms:{depthColor:{value:this.texture},depthWidth:{value:t.z},depthHeight:{value:t.w}}});this.mesh=new qt(new Fr(20,20),i)}return this.mesh}reset(){this.texture=null,this.mesh=null}getDepthTexture(){return this.texture}},dd=class extends li{constructor(e,t){super();let i=this,r=null,s=1,o=null,a="local-floor",c=1,l=null,u=null,d=null,f=null,p=null,_=null,g=typeof XRWebGLBinding<"u",m=new hd,h={},y=t.getContextAttributes(),x=null,v=null,w=[],A=[],C=new Re,N=null,S=new Gt;S.viewport=new It;let E=new Gt;E.viewport=new It;let P=[S,E],F=new el,z=null,G=null;this.cameraAutoUpdate=!0,this.enabled=!1,this.isPresenting=!1,this.getController=function(q){let Z=w[q];return Z===void 0&&(Z=new Ls,w[q]=Z),Z.getTargetRaySpace()},this.getControllerGrip=function(q){let Z=w[q];return Z===void 0&&(Z=new Ls,w[q]=Z),Z.getGripSpace()},this.getHand=function(q){let Z=w[q];return Z===void 0&&(Z=new Ls,w[q]=Z),Z.getHandSpace()};function j(q){let Z=A.indexOf(q.inputSource);if(Z===-1)return;let pe=w[Z];pe!==void 0&&(pe.update(q.inputSource,q.frame,l||o),pe.dispatchEvent({type:q.type,data:q.inputSource}))}function W(){r.removeEventListener("select",j),r.removeEventListener("selectstart",j),r.removeEventListener("selectend",j),r.removeEventListener("squeeze",j),r.removeEventListener("squeezestart",j),r.removeEventListener("squeezeend",j),r.removeEventListener("end",W),r.removeEventListener("inputsourceschange",ie);for(let q=0;q<w.length;q++){let Z=A[q];Z!==null&&(A[q]=null,w[q].disconnect(Z))}z=null,G=null,m.reset();for(let q in h)delete h[q];e.setRenderTarget(x),p=null,f=null,d=null,r=null,v=null,at.stop(),i.isPresenting=!1,e.setPixelRatio(N),e.setSize(C.width,C.height,!1),i.dispatchEvent({type:"sessionend"})}this.setFramebufferScaleFactor=function(q){s=q,i.isPresenting===!0&&console.warn("THREE.WebXRManager: Cannot change framebuffer scale while presenting.")},this.setReferenceSpaceType=function(q){a=q,i.isPresenting===!0&&console.warn("THREE.WebXRManager: Cannot change reference space type while presenting.")},this.getReferenceSpace=function(){return l||o},this.setReferenceSpace=function(q){l=q},this.getBaseLayer=function(){return f!==null?f:p},this.getBinding=function(){return d===null&&g&&(d=new XRWebGLBinding(r,t)),d},this.getFrame=function(){return _},this.getSession=function(){return r},this.setSession=async function(q){if(r=q,r!==null){if(x=e.getRenderTarget(),r.addEventListener("select",j),r.addEventListener("selectstart",j),r.addEventListener("selectend",j),r.addEventListener("squeeze",j),r.addEventListener("squeezestart",j),r.addEventListener("squeezeend",j),r.addEventListener("end",W),r.addEventListener("inputsourceschange",ie),y.xrCompatible!==!0&&await t.makeXRCompatible(),N=e.getPixelRatio(),e.getSize(C),g&&"createProjectionLayer"in XRWebGLBinding.prototype){let pe=null,Fe=null,we=null;y.depth&&(we=y.stencil?t.DEPTH24_STENCIL8:t.DEPTH_COMPONENT24,pe=y.stencil?Vs:Cs,Fe=y.stencil?zs:lr);let nt={colorFormat:t.RGBA8,depthFormat:we,scaleFactor:s};d=this.getBinding(),f=d.createProjectionLayer(nt),r.updateRenderState({layers:[f]}),e.setPixelRatio(1),e.setSize(f.textureWidth,f.textureHeight,!1),v=new ui(f.textureWidth,f.textureHeight,{format:Vn,type:gi,depthTexture:new Wo(f.textureWidth,f.textureHeight,Fe,void 0,void 0,void 0,void 0,void 0,void 0,pe),stencilBuffer:y.stencil,colorSpace:e.outputColorSpace,samples:y.antialias?4:0,resolveDepthBuffer:f.ignoreDepthValues===!1,resolveStencilBuffer:f.ignoreDepthValues===!1})}else{let pe={antialias:y.antialias,alpha:!0,depth:y.depth,stencil:y.stencil,framebufferScaleFactor:s};p=new XRWebGLLayer(r,t,pe),r.updateRenderState({baseLayer:p}),e.setPixelRatio(1),e.setSize(p.framebufferWidth,p.framebufferHeight,!1),v=new ui(p.framebufferWidth,p.framebufferHeight,{format:Vn,type:gi,colorSpace:e.outputColorSpace,stencilBuffer:y.stencil,resolveDepthBuffer:p.ignoreDepthValues===!1,resolveStencilBuffer:p.ignoreDepthValues===!1})}v.isXRRenderTarget=!0,this.setFoveation(c),l=null,o=await r.requestReferenceSpace(a),at.setContext(r),at.start(),i.isPresenting=!0,i.dispatchEvent({type:"sessionstart"})}},this.getEnvironmentBlendMode=function(){if(r!==null)return r.environmentBlendMode},this.getDepthTexture=function(){return m.getDepthTexture()};function ie(q){for(let Z=0;Z<q.removed.length;Z++){let pe=q.removed[Z],Fe=A.indexOf(pe);Fe>=0&&(A[Fe]=null,w[Fe].disconnect(pe))}for(let Z=0;Z<q.added.length;Z++){let pe=q.added[Z],Fe=A.indexOf(pe);if(Fe===-1){for(let nt=0;nt<w.length;nt++)if(nt>=A.length){A.push(pe),Fe=nt;break}else if(A[nt]===null){A[nt]=pe,Fe=nt;break}if(Fe===-1)break}let we=w[Fe];we&&we.connect(pe)}}let V=new D,ae=new D;function he(q,Z,pe){V.setFromMatrixPosition(Z.matrixWorld),ae.setFromMatrixPosition(pe.matrixWorld);let Fe=V.distanceTo(ae),we=Z.projectionMatrix.elements,nt=pe.projectionMatrix.elements,Zt=we[14]/(we[10]-1),R=we[14]/(we[10]+1),Tt=(we[9]+1)/we[5],Be=(we[9]-1)/we[5],Ne=(we[8]-1)/we[0],_e=(nt[8]+1)/nt[0],At=Zt*Ne,ye=Zt*_e,Ge=Fe/(-Ne+_e),Vt=Ge*-Ne;if(Z.matrixWorld.decompose(q.position,q.quaternion,q.scale),q.translateX(Vt),q.translateZ(Ge),q.matrixWorld.compose(q.position,q.quaternion,q.scale),q.matrixWorldInverse.copy(q.matrixWorld).invert(),we[10]===-1)q.projectionMatrix.copy(Z.projectionMatrix),q.projectionMatrixInverse.copy(Z.projectionMatrixInverse);else{let Nt=Zt+Ge,T=R+Ge,b=At-Vt,O=ye+(Fe-Vt),H=Tt*R/T*Nt,Y=Be*R/T*Nt;q.projectionMatrix.makePerspective(b,O,H,Y,Nt,T),q.projectionMatrixInverse.copy(q.projectionMatrix).invert()}}function Te(q,Z){Z===null?q.matrixWorld.copy(q.matrix):q.matrixWorld.multiplyMatrices(Z.matrixWorld,q.matrix),q.matrixWorldInverse.copy(q.matrixWorld).invert()}this.updateCamera=function(q){if(r===null)return;let Z=q.near,pe=q.far;m.texture!==null&&(m.depthNear>0&&(Z=m.depthNear),m.depthFar>0&&(pe=m.depthFar)),F.near=E.near=S.near=Z,F.far=E.far=S.far=pe,(z!==F.near||G!==F.far)&&(r.updateRenderState({depthNear:F.near,depthFar:F.far}),z=F.near,G=F.far),F.layers.mask=q.layers.mask|6,S.layers.mask=F.layers.mask&3,E.layers.mask=F.layers.mask&5;let Fe=q.parent,we=F.cameras;Te(F,Fe);for(let nt=0;nt<we.length;nt++)Te(we[nt],Fe);we.length===2?he(F,S,E):F.projectionMatrix.copy(S.projectionMatrix),Ke(q,F,Fe)};function Ke(q,Z,pe){pe===null?q.matrix.copy(Z.matrixWorld):(q.matrix.copy(pe.matrixWorld),q.matrix.invert(),q.matrix.multiply(Z.matrixWorld)),q.matrix.decompose(q.position,q.quaternion,q.scale),q.updateMatrixWorld(!0),q.projectionMatrix.copy(Z.projectionMatrix),q.projectionMatrixInverse.copy(Z.projectionMatrixInverse),q.isPerspectiveCamera&&(q.fov=Ps*2*Math.atan(1/q.projectionMatrix.elements[5]),q.zoom=1)}this.getCamera=function(){return F},this.getFoveation=function(){if(!(f===null&&p===null))return c},this.setFoveation=function(q){c=q,f!==null&&(f.fixedFoveation=q),p!==null&&p.fixedFoveation!==void 0&&(p.fixedFoveation=q)},this.hasDepthSensing=function(){return m.texture!==null},this.getDepthSensingMesh=function(){return m.getMesh(F)},this.getCameraTexture=function(q){return h[q]};let yt=null;function wt(q,Z){if(u=Z.getViewerPose(l||o),_=Z,u!==null){let pe=u.views;p!==null&&(e.setRenderTargetFramebuffer(v,p.framebuffer),e.setRenderTarget(v));let Fe=!1;pe.length!==F.cameras.length&&(F.cameras.length=0,Fe=!0);for(let R=0;R<pe.length;R++){let Tt=pe[R],Be=null;if(p!==null)Be=p.getViewport(Tt);else{let _e=d.getViewSubImage(f,Tt);Be=_e.viewport,R===0&&(e.setRenderTargetTextures(v,_e.colorTexture,_e.depthStencilTexture),e.setRenderTarget(v))}let Ne=P[R];Ne===void 0&&(Ne=new Gt,Ne.layers.enable(R),Ne.viewport=new It,P[R]=Ne),Ne.matrix.fromArray(Tt.transform.matrix),Ne.matrix.decompose(Ne.position,Ne.quaternion,Ne.scale),Ne.projectionMatrix.fromArray(Tt.projectionMatrix),Ne.projectionMatrixInverse.copy(Ne.projectionMatrix).invert(),Ne.viewport.set(Be.x,Be.y,Be.width,Be.height),R===0&&(F.matrix.copy(Ne.matrix),F.matrix.decompose(F.position,F.quaternion,F.scale)),Fe===!0&&F.cameras.push(Ne)}let we=r.enabledFeatures;if(we&&we.includes("depth-sensing")&&r.depthUsage=="gpu-optimized"&&g){d=i.getBinding();let R=d.getDepthInformation(pe[0]);R&&R.isValid&&R.texture&&m.init(R,r.renderState)}if(we&&we.includes("camera-access")&&g){e.state.unbindTexture(),d=i.getBinding();for(let R=0;R<pe.length;R++){let Tt=pe[R].camera;if(Tt){let Be=h[Tt];Be||(Be=new qo,h[Tt]=Be);let Ne=d.getCameraImage(Tt);Be.sourceTexture=Ne}}}}for(let pe=0;pe<w.length;pe++){let Fe=A[pe],we=w[pe];Fe!==null&&we!==void 0&&we.update(Fe,Z,l||o)}yt&&yt(q,Z),Z.detectedPlanes&&i.dispatchEvent({type:"planesdetected",data:Z}),_=null}let at=new zg;at.setAnimationLoop(wt),this.setAnimationLoop=function(q){yt=q},this.dispose=function(){}}},Hr=new fi,Lw=new dt;function Uw(n,e){function t(m,h){m.matrixAutoUpdate===!0&&m.updateMatrix(),h.value.copy(m.matrix)}function i(m,h){h.color.getRGB(m.fogColor.value,Yh(n)),h.isFog?(m.fogNear.value=h.near,m.fogFar.value=h.far):h.isFogExp2&&(m.fogDensity.value=h.density)}function r(m,h,y,x,v){h.isMeshBasicMaterial||h.isMeshLambertMaterial?s(m,h):h.isMeshToonMaterial?(s(m,h),d(m,h)):h.isMeshPhongMaterial?(s(m,h),u(m,h)):h.isMeshStandardMaterial?(s(m,h),f(m,h),h.isMeshPhysicalMaterial&&p(m,h,v)):h.isMeshMatcapMaterial?(s(m,h),_(m,h)):h.isMeshDepthMaterial?s(m,h):h.isMeshDistanceMaterial?(s(m,h),g(m,h)):h.isMeshNormalMaterial?s(m,h):h.isLineBasicMaterial?(o(m,h),h.isLineDashedMaterial&&a(m,h)):h.isPointsMaterial?c(m,h,y,x):h.isSpriteMaterial?l(m,h):h.isShadowMaterial?(m.color.value.copy(h.color),m.opacity.value=h.opacity):h.isShaderMaterial&&(h.uniformsNeedUpdate=!1)}function s(m,h){m.opacity.value=h.opacity,h.color&&m.diffuse.value.copy(h.color),h.emissive&&m.emissive.value.copy(h.emissive).multiplyScalar(h.emissiveIntensity),h.map&&(m.map.value=h.map,t(h.map,m.mapTransform)),h.alphaMap&&(m.alphaMap.value=h.alphaMap,t(h.alphaMap,m.alphaMapTransform)),h.bumpMap&&(m.bumpMap.value=h.bumpMap,t(h.bumpMap,m.bumpMapTransform),m.bumpScale.value=h.bumpScale,h.side===hn&&(m.bumpScale.value*=-1)),h.normalMap&&(m.normalMap.value=h.normalMap,t(h.normalMap,m.normalMapTransform),m.normalScale.value.copy(h.normalScale),h.side===hn&&m.normalScale.value.negate()),h.displacementMap&&(m.displacementMap.value=h.displacementMap,t(h.displacementMap,m.displacementMapTransform),m.displacementScale.value=h.displacementScale,m.displacementBias.value=h.displacementBias),h.emissiveMap&&(m.emissiveMap.value=h.emissiveMap,t(h.emissiveMap,m.emissiveMapTransform)),h.specularMap&&(m.specularMap.value=h.specularMap,t(h.specularMap,m.specularMapTransform)),h.alphaTest>0&&(m.alphaTest.value=h.alphaTest);let y=e.get(h),x=y.envMap,v=y.envMapRotation;x&&(m.envMap.value=x,Hr.copy(v),Hr.x*=-1,Hr.y*=-1,Hr.z*=-1,x.isCubeTexture&&x.isRenderTargetTexture===!1&&(Hr.y*=-1,Hr.z*=-1),m.envMapRotation.value.setFromMatrix4(Lw.makeRotationFromEuler(Hr)),m.flipEnvMap.value=x.isCubeTexture&&x.isRenderTargetTexture===!1?-1:1,m.reflectivity.value=h.reflectivity,m.ior.value=h.ior,m.refractionRatio.value=h.refractionRatio),h.lightMap&&(m.lightMap.value=h.lightMap,m.lightMapIntensity.value=h.lightMapIntensity,t(h.lightMap,m.lightMapTransform)),h.aoMap&&(m.aoMap.value=h.aoMap,m.aoMapIntensity.value=h.aoMapIntensity,t(h.aoMap,m.aoMapTransform))}function o(m,h){m.diffuse.value.copy(h.color),m.opacity.value=h.opacity,h.map&&(m.map.value=h.map,t(h.map,m.mapTransform))}function a(m,h){m.dashSize.value=h.dashSize,m.totalSize.value=h.dashSize+h.gapSize,m.scale.value=h.scale}function c(m,h,y,x){m.diffuse.value.copy(h.color),m.opacity.value=h.opacity,m.size.value=h.size*y,m.scale.value=x*.5,h.map&&(m.map.value=h.map,t(h.map,m.uvTransform)),h.alphaMap&&(m.alphaMap.value=h.alphaMap,t(h.alphaMap,m.alphaMapTransform)),h.alphaTest>0&&(m.alphaTest.value=h.alphaTest)}function l(m,h){m.diffuse.value.copy(h.color),m.opacity.value=h.opacity,m.rotation.value=h.rotation,h.map&&(m.map.value=h.map,t(h.map,m.mapTransform)),h.alphaMap&&(m.alphaMap.value=h.alphaMap,t(h.alphaMap,m.alphaMapTransform)),h.alphaTest>0&&(m.alphaTest.value=h.alphaTest)}function u(m,h){m.specular.value.copy(h.specular),m.shininess.value=Math.max(h.shininess,1e-4)}function d(m,h){h.gradientMap&&(m.gradientMap.value=h.gradientMap)}function f(m,h){m.metalness.value=h.metalness,h.metalnessMap&&(m.metalnessMap.value=h.metalnessMap,t(h.metalnessMap,m.metalnessMapTransform)),m.roughness.value=h.roughness,h.roughnessMap&&(m.roughnessMap.value=h.roughnessMap,t(h.roughnessMap,m.roughnessMapTransform)),h.envMap&&(m.envMapIntensity.value=h.envMapIntensity)}function p(m,h,y){m.ior.value=h.ior,h.sheen>0&&(m.sheenColor.value.copy(h.sheenColor).multiplyScalar(h.sheen),m.sheenRoughness.value=h.sheenRoughness,h.sheenColorMap&&(m.sheenColorMap.value=h.sheenColorMap,t(h.sheenColorMap,m.sheenColorMapTransform)),h.sheenRoughnessMap&&(m.sheenRoughnessMap.value=h.sheenRoughnessMap,t(h.sheenRoughnessMap,m.sheenRoughnessMapTransform))),h.clearcoat>0&&(m.clearcoat.value=h.clearcoat,m.clearcoatRoughness.value=h.clearcoatRoughness,h.clearcoatMap&&(m.clearcoatMap.value=h.clearcoatMap,t(h.clearcoatMap,m.clearcoatMapTransform)),h.clearcoatRoughnessMap&&(m.clearcoatRoughnessMap.value=h.clearcoatRoughnessMap,t(h.clearcoatRoughnessMap,m.clearcoatRoughnessMapTransform)),h.clearcoatNormalMap&&(m.clearcoatNormalMap.value=h.clearcoatNormalMap,t(h.clearcoatNormalMap,m.clearcoatNormalMapTransform),m.clearcoatNormalScale.value.copy(h.clearcoatNormalScale),h.side===hn&&m.clearcoatNormalScale.value.negate())),h.dispersion>0&&(m.dispersion.value=h.dispersion),h.iridescence>0&&(m.iridescence.value=h.iridescence,m.iridescenceIOR.value=h.iridescenceIOR,m.iridescenceThicknessMinimum.value=h.iridescenceThicknessRange[0],m.iridescenceThicknessMaximum.value=h.iridescenceThicknessRange[1],h.iridescenceMap&&(m.iridescenceMap.value=h.iridescenceMap,t(h.iridescenceMap,m.iridescenceMapTransform)),h.iridescenceThicknessMap&&(m.iridescenceThicknessMap.value=h.iridescenceThicknessMap,t(h.iridescenceThicknessMap,m.iridescenceThicknessMapTransform))),h.transmission>0&&(m.transmission.value=h.transmission,m.transmissionSamplerMap.value=y.texture,m.transmissionSamplerSize.value.set(y.width,y.height),h.transmissionMap&&(m.transmissionMap.value=h.transmissionMap,t(h.transmissionMap,m.transmissionMapTransform)),m.thickness.value=h.thickness,h.thicknessMap&&(m.thicknessMap.value=h.thicknessMap,t(h.thicknessMap,m.thicknessMapTransform)),m.attenuationDistance.value=h.attenuationDistance,m.attenuationColor.value.copy(h.attenuationColor)),h.anisotropy>0&&(m.anisotropyVector.value.set(h.anisotropy*Math.cos(h.anisotropyRotation),h.anisotropy*Math.sin(h.anisotropyRotation)),h.anisotropyMap&&(m.anisotropyMap.value=h.anisotropyMap,t(h.anisotropyMap,m.anisotropyMapTransform))),m.specularIntensity.value=h.specularIntensity,m.specularColor.value.copy(h.specularColor),h.specularColorMap&&(m.specularColorMap.value=h.specularColorMap,t(h.specularColorMap,m.specularColorMapTransform)),h.specularIntensityMap&&(m.specularIntensityMap.value=h.specularIntensityMap,t(h.specularIntensityMap,m.specularIntensityMapTransform))}function _(m,h){h.matcap&&(m.matcap.value=h.matcap)}function g(m,h){let y=e.get(h).light;m.referencePosition.value.setFromMatrixPosition(y.matrixWorld),m.nearDistance.value=y.shadow.camera.near,m.farDistance.value=y.shadow.camera.far}return{refreshFogUniforms:i,refreshMaterialUniforms:r}}function Ow(n,e,t,i){let r={},s={},o=[],a=n.getParameter(n.MAX_UNIFORM_BUFFER_BINDINGS);function c(y,x){let v=x.program;i.uniformBlockBinding(y,v)}function l(y,x){let v=r[y.id];v===void 0&&(_(y),v=u(y),r[y.id]=v,y.addEventListener("dispose",m));let w=x.program;i.updateUBOMapping(y,w);let A=e.render.frame;s[y.id]!==A&&(f(y),s[y.id]=A)}function u(y){let x=d();y.__bindingPointIndex=x;let v=n.createBuffer(),w=y.__size,A=y.usage;return n.bindBuffer(n.UNIFORM_BUFFER,v),n.bufferData(n.UNIFORM_BUFFER,w,A),n.bindBuffer(n.UNIFORM_BUFFER,null),n.bindBufferBase(n.UNIFORM_BUFFER,x,v),v}function d(){for(let y=0;y<a;y++)if(o.indexOf(y)===-1)return o.push(y),y;return console.error("THREE.WebGLRenderer: Maximum number of simultaneously usable uniforms groups reached."),0}function f(y){let x=r[y.id],v=y.uniforms,w=y.__cache;n.bindBuffer(n.UNIFORM_BUFFER,x);for(let A=0,C=v.length;A<C;A++){let N=Array.isArray(v[A])?v[A]:[v[A]];for(let S=0,E=N.length;S<E;S++){let P=N[S];if(p(P,A,S,w)===!0){let F=P.__offset,z=Array.isArray(P.value)?P.value:[P.value],G=0;for(let j=0;j<z.length;j++){let W=z[j],ie=g(W);typeof W=="number"||typeof W=="boolean"?(P.__data[0]=W,n.bufferSubData(n.UNIFORM_BUFFER,F+G,P.__data)):W.isMatrix3?(P.__data[0]=W.elements[0],P.__data[1]=W.elements[1],P.__data[2]=W.elements[2],P.__data[3]=0,P.__data[4]=W.elements[3],P.__data[5]=W.elements[4],P.__data[6]=W.elements[5],P.__data[7]=0,P.__data[8]=W.elements[6],P.__data[9]=W.elements[7],P.__data[10]=W.elements[8],P.__data[11]=0):(W.toArray(P.__data,G),G+=ie.storage/Float32Array.BYTES_PER_ELEMENT)}n.bufferSubData(n.UNIFORM_BUFFER,F,P.__data)}}}n.bindBuffer(n.UNIFORM_BUFFER,null)}function p(y,x,v,w){let A=y.value,C=x+"_"+v;if(w[C]===void 0)return typeof A=="number"||typeof A=="boolean"?w[C]=A:w[C]=A.clone(),!0;{let N=w[C];if(typeof A=="number"||typeof A=="boolean"){if(N!==A)return w[C]=A,!0}else if(N.equals(A)===!1)return N.copy(A),!0}return!1}function _(y){let x=y.uniforms,v=0,w=16;for(let C=0,N=x.length;C<N;C++){let S=Array.isArray(x[C])?x[C]:[x[C]];for(let E=0,P=S.length;E<P;E++){let F=S[E],z=Array.isArray(F.value)?F.value:[F.value];for(let G=0,j=z.length;G<j;G++){let W=z[G],ie=g(W),V=v%w,ae=V%ie.boundary,he=V+ae;v+=ae,he!==0&&w-he<ie.storage&&(v+=w-he),F.__data=new Float32Array(ie.storage/Float32Array.BYTES_PER_ELEMENT),F.__offset=v,v+=ie.storage}}}let A=v%w;return A>0&&(v+=w-A),y.__size=v,y.__cache={},this}function g(y){let x={boundary:0,storage:0};return typeof y=="number"||typeof y=="boolean"?(x.boundary=4,x.storage=4):y.isVector2?(x.boundary=8,x.storage=8):y.isVector3||y.isColor?(x.boundary=16,x.storage=12):y.isVector4?(x.boundary=16,x.storage=16):y.isMatrix3?(x.boundary=48,x.storage=48):y.isMatrix4?(x.boundary=64,x.storage=64):y.isTexture?console.warn("THREE.WebGLRenderer: Texture samplers can not be part of an uniforms group."):console.warn("THREE.WebGLRenderer: Unsupported uniform value type.",y),x}function m(y){let x=y.target;x.removeEventListener("dispose",m);let v=o.indexOf(x.__bindingPointIndex);o.splice(v,1),n.deleteBuffer(r[x.id]),delete r[x.id],delete s[x.id]}function h(){for(let y in r)n.deleteBuffer(r[y]);o=[],r={},s={}}return{bind:c,update:l,dispose:h}}var Zl=class{constructor(e={}){let{canvas:t=hg(),context:i=null,depth:r=!0,stencil:s=!1,alpha:o=!1,antialias:a=!1,premultipliedAlpha:c=!0,preserveDrawingBuffer:l=!1,powerPreference:u="default",failIfMajorPerformanceCaveat:d=!1,reversedDepthBuffer:f=!1}=e;this.isWebGLRenderer=!0;let p;if(i!==null){if(typeof WebGLRenderingContext<"u"&&i instanceof WebGLRenderingContext)throw new Error("THREE.WebGLRenderer: WebGL 1 is not supported since r163.");p=i.getContextAttributes().alpha}else p=o;let _=new Uint32Array(4),g=new Int32Array(4),m=null,h=null,y=[],x=[];this.domElement=t,this.debug={checkShaderErrors:!0,onShaderError:null},this.autoClear=!0,this.autoClearColor=!0,this.autoClearDepth=!0,this.autoClearStencil=!0,this.sortObjects=!0,this.clippingPlanes=[],this.localClippingEnabled=!1,this.toneMapping=Fi,this.toneMappingExposure=1,this.transmissionResolutionScale=1;let v=this,w=!1;this._outputColorSpace=Qt;let A=0,C=0,N=null,S=-1,E=null,P=new It,F=new It,z=null,G=new Je(0),j=0,W=t.width,ie=t.height,V=1,ae=null,he=null,Te=new It(0,0,W,ie),Ke=new It(0,0,W,ie),yt=!1,wt=new $o,at=!1,q=!1,Z=new dt,pe=new D,Fe=new It,we={background:null,fog:null,environment:null,overrideMaterial:null,isScene:!0},nt=!1;function Zt(){return N===null?V:1}let R=i;function Tt(M,L){return t.getContext(M,L)}try{let M={alpha:!0,depth:r,stencil:s,antialias:a,premultipliedAlpha:c,preserveDrawingBuffer:l,powerPreference:u,failIfMajorPerformanceCaveat:d};if("setAttribute"in t&&t.setAttribute("data-engine",`three.js r${"180"}`),t.addEventListener("webglcontextlost",se,!1),t.addEventListener("webglcontextrestored",fe,!1),t.addEventListener("webglcontextcreationerror",J,!1),R===null){let L="webgl2";if(R=Tt(L,M),R===null)throw Tt(L)?new Error("Error creating WebGL context with your selected attributes."):new Error("Error creating WebGL context.")}}catch(M){throw console.error("THREE.WebGLRenderer: "+M.message),M}let Be,Ne,_e,At,ye,Ge,Vt,Nt,T,b,O,H,Y,$,Ee,re,ve,Se,ee,ue,De,Me,ce,$e;function I(){Be=new eE(R),Be.init(),Me=new Iw(R,Be),Ne=new XM(R,Be,e,Me),_e=new Cw(R,Be),Ne.reversedDepthBuffer&&f&&_e.buffers.depth.setReversed(!0),At=new iE(R),ye=new gw,Ge=new Pw(R,Be,_e,ye,Ne,Me,At),Vt=new YM(v),Nt=new QM(v),T=new lb(R),ce=new WM(R,T),b=new tE(R,T,At,ce),O=new sE(R,b,T,At),ee=new rE(R,Ne,Ge),re=new jM(ye),H=new mw(v,Vt,Nt,Be,Ne,ce,re),Y=new Uw(v,ye),$=new yw,Ee=new Ew(Be),Se=new GM(v,Vt,Nt,_e,O,p,c),ve=new Aw(v,O,Ne),$e=new Ow(R,At,Ne,_e),ue=new qM(R,Be,At),De=new nE(R,Be,At),At.programs=H.programs,v.capabilities=Ne,v.extensions=Be,v.properties=ye,v.renderLists=$,v.shadowMap=ve,v.state=_e,v.info=At}I();let te=new dd(v,R);this.xr=te,this.getContext=function(){return R},this.getContextAttributes=function(){return R.getContextAttributes()},this.forceContextLoss=function(){let M=Be.get("WEBGL_lose_context");M&&M.loseContext()},this.forceContextRestore=function(){let M=Be.get("WEBGL_lose_context");M&&M.restoreContext()},this.getPixelRatio=function(){return V},this.setPixelRatio=function(M){M!==void 0&&(V=M,this.setSize(W,ie,!1))},this.getSize=function(M){return M.set(W,ie)},this.setSize=function(M,L,k=!0){if(te.isPresenting){console.warn("THREE.WebGLRenderer: Can't change size while VR device is presenting.");return}W=M,ie=L,t.width=Math.floor(M*V),t.height=Math.floor(L*V),k===!0&&(t.style.width=M+"px",t.style.height=L+"px"),this.setViewport(0,0,M,L)},this.getDrawingBufferSize=function(M){return M.set(W*V,ie*V).floor()},this.setDrawingBufferSize=function(M,L,k){W=M,ie=L,V=k,t.width=Math.floor(M*k),t.height=Math.floor(L*k),this.setViewport(0,0,M,L)},this.getCurrentViewport=function(M){return M.copy(P)},this.getViewport=function(M){return M.copy(Te)},this.setViewport=function(M,L,k,B){M.isVector4?Te.set(M.x,M.y,M.z,M.w):Te.set(M,L,k,B),_e.viewport(P.copy(Te).multiplyScalar(V).round())},this.getScissor=function(M){return M.copy(Ke)},this.setScissor=function(M,L,k,B){M.isVector4?Ke.set(M.x,M.y,M.z,M.w):Ke.set(M,L,k,B),_e.scissor(F.copy(Ke).multiplyScalar(V).round())},this.getScissorTest=function(){return yt},this.setScissorTest=function(M){_e.setScissorTest(yt=M)},this.setOpaqueSort=function(M){ae=M},this.setTransparentSort=function(M){he=M},this.getClearColor=function(M){return M.copy(Se.getClearColor())},this.setClearColor=function(){Se.setClearColor(...arguments)},this.getClearAlpha=function(){return Se.getClearAlpha()},this.setClearAlpha=function(){Se.setClearAlpha(...arguments)},this.clear=function(M=!0,L=!0,k=!0){let B=0;if(M){let U=!1;if(N!==null){let Q=N.texture.format;U=Q===_l||Q===gl||Q===ml}if(U){let Q=N.texture.type,le=Q===gi||Q===lr||Q===ks||Q===zs||Q===dl||Q===fl,me=Se.getClearColor(),de=Se.getClearAlpha(),Ie=me.r,Le=me.g,Ae=me.b;le?(_[0]=Ie,_[1]=Le,_[2]=Ae,_[3]=de,R.clearBufferuiv(R.COLOR,0,_)):(g[0]=Ie,g[1]=Le,g[2]=Ae,g[3]=de,R.clearBufferiv(R.COLOR,0,g))}else B|=R.COLOR_BUFFER_BIT}L&&(B|=R.DEPTH_BUFFER_BIT),k&&(B|=R.STENCIL_BUFFER_BIT,this.state.buffers.stencil.setMask(4294967295)),R.clear(B)},this.clearColor=function(){this.clear(!0,!1,!1)},this.clearDepth=function(){this.clear(!1,!0,!1)},this.clearStencil=function(){this.clear(!1,!1,!0)},this.dispose=function(){t.removeEventListener("webglcontextlost",se,!1),t.removeEventListener("webglcontextrestored",fe,!1),t.removeEventListener("webglcontextcreationerror",J,!1),Se.dispose(),$.dispose(),Ee.dispose(),ye.dispose(),Vt.dispose(),Nt.dispose(),O.dispose(),ce.dispose(),$e.dispose(),H.dispose(),te.dispose(),te.removeEventListener("sessionstart",ci),te.removeEventListener("sessionend",$p),Tr.stop()};function se(M){M.preventDefault(),console.log("THREE.WebGLRenderer: Context Lost."),w=!0}function fe(){console.log("THREE.WebGLRenderer: Context Restored."),w=!1;let M=At.autoReset,L=ve.enabled,k=ve.autoUpdate,B=ve.needsUpdate,U=ve.type;I(),At.autoReset=M,ve.enabled=L,ve.autoUpdate=k,ve.needsUpdate=B,ve.type=U}function J(M){console.error("THREE.WebGLRenderer: A WebGL context could not be created. Reason: ",M.statusMessage)}function X(M){let L=M.target;L.removeEventListener("dispose",X),ge(L)}function ge(M){ke(M),ye.remove(M)}function ke(M){let L=ye.get(M).programs;L!==void 0&&(L.forEach(function(k){H.releaseProgram(k)}),M.isShaderMaterial&&H.releaseShaderCache(M))}this.renderBufferDirect=function(M,L,k,B,U,Q){L===null&&(L=we);let le=U.isMesh&&U.matrixWorld.determinant()<0,me=tx(M,L,k,B,U);_e.setMaterial(B,le);let de=k.index,Ie=1;if(B.wireframe===!0){if(de=b.getWireframeAttribute(k),de===void 0)return;Ie=2}let Le=k.drawRange,Ae=k.attributes.position,Qe=Le.start*Ie,ft=(Le.start+Le.count)*Ie;Q!==null&&(Qe=Math.max(Qe,Q.start*Ie),ft=Math.min(ft,(Q.start+Q.count)*Ie)),de!==null?(Qe=Math.max(Qe,0),ft=Math.min(ft,de.count)):Ae!=null&&(Qe=Math.max(Qe,0),ft=Math.min(ft,Ae.count));let Pt=ft-Qe;if(Pt<0||Pt===1/0)return;ce.setup(U,B,me,k,de);let xt,gt=ue;if(de!==null&&(xt=T.get(de),gt=De,gt.setIndex(xt)),U.isMesh)B.wireframe===!0?(_e.setLineWidth(B.wireframeLinewidth*Zt()),gt.setMode(R.LINES)):gt.setMode(R.TRIANGLES);else if(U.isLine){let Ce=B.linewidth;Ce===void 0&&(Ce=1),_e.setLineWidth(Ce*Zt()),U.isLineSegments?gt.setMode(R.LINES):U.isLineLoop?gt.setMode(R.LINE_LOOP):gt.setMode(R.LINE_STRIP)}else U.isPoints?gt.setMode(R.POINTS):U.isSprite&&gt.setMode(R.TRIANGLES);if(U.isBatchedMesh)if(U._multiDrawInstances!==null)Is("THREE.WebGLRenderer: renderMultiDrawInstances has been deprecated and will be removed in r184. Append to renderMultiDraw arguments and use indirection."),gt.renderMultiDrawInstances(U._multiDrawStarts,U._multiDrawCounts,U._multiDrawCount,U._multiDrawInstances);else if(Be.get("WEBGL_multi_draw"))gt.renderMultiDraw(U._multiDrawStarts,U._multiDrawCounts,U._multiDrawCount);else{let Ce=U._multiDrawStarts,Rt=U._multiDrawCounts,ot=U._multiDrawCount,Cn=de?T.get(de).bytesPerElement:1,us=ye.get(B).currentProgram.getUniforms();for(let Pn=0;Pn<ot;Pn++)us.setValue(R,"_gl_DrawID",Pn),gt.render(Ce[Pn]/Cn,Rt[Pn])}else if(U.isInstancedMesh)gt.renderInstances(Qe,Pt,U.count);else if(k.isInstancedBufferGeometry){let Ce=k._maxInstanceCount!==void 0?k._maxInstanceCount:1/0,Rt=Math.min(k.instanceCount,Ce);gt.renderInstances(Qe,Pt,Rt)}else gt.render(Qe,Pt)};function vt(M,L,k){M.transparent===!0&&M.side===Ln&&M.forceSinglePass===!1?(M.side=hn,M.needsUpdate=!0,Ja(M,L,k),M.side=Ni,M.needsUpdate=!0,Ja(M,L,k),M.side=Ln):Ja(M,L,k)}this.compile=function(M,L,k=null){k===null&&(k=M),h=Ee.get(k),h.init(L),x.push(h),k.traverseVisible(function(U){U.isLight&&U.layers.test(L.layers)&&(h.pushLight(U),U.castShadow&&h.pushShadow(U))}),M!==k&&M.traverseVisible(function(U){U.isLight&&U.layers.test(L.layers)&&(h.pushLight(U),U.castShadow&&h.pushShadow(U))}),h.setupLights();let B=new Set;return M.traverse(function(U){if(!(U.isMesh||U.isPoints||U.isLine||U.isSprite))return;let Q=U.material;if(Q)if(Array.isArray(Q))for(let le=0;le<Q.length;le++){let me=Q[le];vt(me,k,U),B.add(me)}else vt(Q,k,U),B.add(Q)}),h=x.pop(),B},this.compileAsync=function(M,L,k=null){let B=this.compile(M,L,k);return new Promise(U=>{function Q(){if(B.forEach(function(le){ye.get(le).currentProgram.isReady()&&B.delete(le)}),B.size===0){U(M);return}setTimeout(Q,10)}Be.get("KHR_parallel_shader_compile")!==null?Q():setTimeout(Q,10)})};let ct=null;function Mi(M){ct&&ct(M)}function ci(){Tr.stop()}function $p(){Tr.start()}let Tr=new zg;Tr.setAnimationLoop(Mi),typeof self<"u"&&Tr.setContext(self),this.setAnimationLoop=function(M){ct=M,te.setAnimationLoop(M),M===null?Tr.stop():Tr.start()},te.addEventListener("sessionstart",ci),te.addEventListener("sessionend",$p),this.render=function(M,L){if(L!==void 0&&L.isCamera!==!0){console.error("THREE.WebGLRenderer.render: camera is not an instance of THREE.Camera.");return}if(w===!0)return;if(M.matrixWorldAutoUpdate===!0&&M.updateMatrixWorld(),L.parent===null&&L.matrixWorldAutoUpdate===!0&&L.updateMatrixWorld(),te.enabled===!0&&te.isPresenting===!0&&(te.cameraAutoUpdate===!0&&te.updateCamera(L),L=te.getCamera()),M.isScene===!0&&M.onBeforeRender(v,M,L,N),h=Ee.get(M,x.length),h.init(L),x.push(h),Z.multiplyMatrices(L.projectionMatrix,L.matrixWorldInverse),wt.setFromProjectionMatrix(Z,Jn,L.reversedDepth),q=this.localClippingEnabled,at=re.init(this.clippingPlanes,q),m=$.get(M,y.length),m.init(),y.push(m),te.enabled===!0&&te.isPresenting===!0){let Q=v.xr.getDepthSensingMesh();Q!==null&&Qu(Q,L,-1/0,v.sortObjects)}Qu(M,L,0,v.sortObjects),m.finish(),v.sortObjects===!0&&m.sort(ae,he),nt=te.enabled===!1||te.isPresenting===!1||te.hasDepthSensing()===!1,nt&&Se.addToRenderList(m,M),this.info.render.frame++,at===!0&&re.beginShadows();let k=h.state.shadowsArray;ve.render(k,M,L),at===!0&&re.endShadows(),this.info.autoReset===!0&&this.info.reset();let B=m.opaque,U=m.transmissive;if(h.setupLights(),L.isArrayCamera){let Q=L.cameras;if(U.length>0)for(let le=0,me=Q.length;le<me;le++){let de=Q[le];Gp(B,U,M,de)}nt&&Se.render(M);for(let le=0,me=Q.length;le<me;le++){let de=Q[le];Hp(m,M,de,de.viewport)}}else U.length>0&&Gp(B,U,M,L),nt&&Se.render(M),Hp(m,M,L);N!==null&&C===0&&(Ge.updateMultisampleRenderTarget(N),Ge.updateRenderTargetMipmap(N)),M.isScene===!0&&M.onAfterRender(v,M,L),ce.resetDefaultState(),S=-1,E=null,x.pop(),x.length>0?(h=x[x.length-1],at===!0&&re.setGlobalState(v.clippingPlanes,h.state.camera)):h=null,y.pop(),y.length>0?m=y[y.length-1]:m=null};function Qu(M,L,k,B){if(M.visible===!1)return;if(M.layers.test(L.layers)){if(M.isGroup)k=M.renderOrder;else if(M.isLOD)M.autoUpdate===!0&&M.update(L);else if(M.isLight)h.pushLight(M),M.castShadow&&h.pushShadow(M);else if(M.isSprite){if(!M.frustumCulled||wt.intersectsSprite(M)){B&&Fe.setFromMatrixPosition(M.matrixWorld).applyMatrix4(Z);let le=O.update(M),me=M.material;me.visible&&m.push(M,le,me,k,Fe.z,null)}}else if((M.isMesh||M.isLine||M.isPoints)&&(!M.frustumCulled||wt.intersectsObject(M))){let le=O.update(M),me=M.material;if(B&&(M.boundingSphere!==void 0?(M.boundingSphere===null&&M.computeBoundingSphere(),Fe.copy(M.boundingSphere.center)):(le.boundingSphere===null&&le.computeBoundingSphere(),Fe.copy(le.boundingSphere.center)),Fe.applyMatrix4(M.matrixWorld).applyMatrix4(Z)),Array.isArray(me)){let de=le.groups;for(let Ie=0,Le=de.length;Ie<Le;Ie++){let Ae=de[Ie],Qe=me[Ae.materialIndex];Qe&&Qe.visible&&m.push(M,le,Qe,k,Fe.z,Ae)}}else me.visible&&m.push(M,le,me,k,Fe.z,null)}}let Q=M.children;for(let le=0,me=Q.length;le<me;le++)Qu(Q[le],L,k,B)}function Hp(M,L,k,B){let U=M.opaque,Q=M.transmissive,le=M.transparent;h.setupLightsView(k),at===!0&&re.setGlobalState(v.clippingPlanes,k),B&&_e.viewport(P.copy(B)),U.length>0&&Ka(U,L,k),Q.length>0&&Ka(Q,L,k),le.length>0&&Ka(le,L,k),_e.buffers.depth.setTest(!0),_e.buffers.depth.setMask(!0),_e.buffers.color.setMask(!0),_e.setPolygonOffset(!1)}function Gp(M,L,k,B){if((k.isScene===!0?k.overrideMaterial:null)!==null)return;h.state.transmissionRenderTarget[B.id]===void 0&&(h.state.transmissionRenderTarget[B.id]=new ui(1,1,{generateMipmaps:!0,type:Be.has("EXT_color_buffer_half_float")||Be.has("EXT_color_buffer_float")?Bs:gi,minFilter:cr,samples:4,stencilBuffer:s,resolveDepthBuffer:!1,resolveStencilBuffer:!1,colorSpace:rt.workingColorSpace}));let Q=h.state.transmissionRenderTarget[B.id],le=B.viewport||P;Q.setSize(le.z*v.transmissionResolutionScale,le.w*v.transmissionResolutionScale);let me=v.getRenderTarget(),de=v.getActiveCubeFace(),Ie=v.getActiveMipmapLevel();v.setRenderTarget(Q),v.getClearColor(G),j=v.getClearAlpha(),j<1&&v.setClearColor(16777215,.5),v.clear(),nt&&Se.render(k);let Le=v.toneMapping;v.toneMapping=Fi;let Ae=B.viewport;if(B.viewport!==void 0&&(B.viewport=void 0),h.setupLightsView(B),at===!0&&re.setGlobalState(v.clippingPlanes,B),Ka(M,k,B),Ge.updateMultisampleRenderTarget(Q),Ge.updateRenderTargetMipmap(Q),Be.has("WEBGL_multisampled_render_to_texture")===!1){let Qe=!1;for(let ft=0,Pt=L.length;ft<Pt;ft++){let xt=L[ft],gt=xt.object,Ce=xt.geometry,Rt=xt.material,ot=xt.group;if(Rt.side===Ln&&gt.layers.test(B.layers)){let Cn=Rt.side;Rt.side=hn,Rt.needsUpdate=!0,Wp(gt,k,B,Ce,Rt,ot),Rt.side=Cn,Rt.needsUpdate=!0,Qe=!0}}Qe===!0&&(Ge.updateMultisampleRenderTarget(Q),Ge.updateRenderTargetMipmap(Q))}v.setRenderTarget(me,de,Ie),v.setClearColor(G,j),Ae!==void 0&&(B.viewport=Ae),v.toneMapping=Le}function Ka(M,L,k){let B=L.isScene===!0?L.overrideMaterial:null;for(let U=0,Q=M.length;U<Q;U++){let le=M[U],me=le.object,de=le.geometry,Ie=le.group,Le=le.material;Le.allowOverride===!0&&B!==null&&(Le=B),me.layers.test(k.layers)&&Wp(me,L,k,de,Le,Ie)}}function Wp(M,L,k,B,U,Q){M.onBeforeRender(v,L,k,B,U,Q),M.modelViewMatrix.multiplyMatrices(k.matrixWorldInverse,M.matrixWorld),M.normalMatrix.getNormalMatrix(M.modelViewMatrix),U.onBeforeRender(v,L,k,B,M,Q),U.transparent===!0&&U.side===Ln&&U.forceSinglePass===!1?(U.side=hn,U.needsUpdate=!0,v.renderBufferDirect(k,L,B,U,M,Q),U.side=Ni,U.needsUpdate=!0,v.renderBufferDirect(k,L,B,U,M,Q),U.side=Ln):v.renderBufferDirect(k,L,B,U,M,Q),M.onAfterRender(v,L,k,B,U,Q)}function Ja(M,L,k){L.isScene!==!0&&(L=we);let B=ye.get(M),U=h.state.lights,Q=h.state.shadowsArray,le=U.state.version,me=H.getParameters(M,U.state,Q,L,k),de=H.getProgramCacheKey(me),Ie=B.programs;B.environment=M.isMeshStandardMaterial?L.environment:null,B.fog=L.fog,B.envMap=(M.isMeshStandardMaterial?Nt:Vt).get(M.envMap||B.environment),B.envMapRotation=B.environment!==null&&M.envMap===null?L.environmentRotation:M.envMapRotation,Ie===void 0&&(M.addEventListener("dispose",X),Ie=new Map,B.programs=Ie);let Le=Ie.get(de);if(Le!==void 0){if(B.currentProgram===Le&&B.lightsStateVersion===le)return Xp(M,me),Le}else me.uniforms=H.getUniforms(M),M.onBeforeCompile(me,v),Le=H.acquireProgram(me,de),Ie.set(de,Le),B.uniforms=me.uniforms;let Ae=B.uniforms;return(!M.isShaderMaterial&&!M.isRawShaderMaterial||M.clipping===!0)&&(Ae.clippingPlanes=re.uniform),Xp(M,me),B.needsLights=ix(M),B.lightsStateVersion=le,B.needsLights&&(Ae.ambientLightColor.value=U.state.ambient,Ae.lightProbe.value=U.state.probe,Ae.directionalLights.value=U.state.directional,Ae.directionalLightShadows.value=U.state.directionalShadow,Ae.spotLights.value=U.state.spot,Ae.spotLightShadows.value=U.state.spotShadow,Ae.rectAreaLights.value=U.state.rectArea,Ae.ltc_1.value=U.state.rectAreaLTC1,Ae.ltc_2.value=U.state.rectAreaLTC2,Ae.pointLights.value=U.state.point,Ae.pointLightShadows.value=U.state.pointShadow,Ae.hemisphereLights.value=U.state.hemi,Ae.directionalShadowMap.value=U.state.directionalShadowMap,Ae.directionalShadowMatrix.value=U.state.directionalShadowMatrix,Ae.spotShadowMap.value=U.state.spotShadowMap,Ae.spotLightMatrix.value=U.state.spotLightMatrix,Ae.spotLightMap.value=U.state.spotLightMap,Ae.pointShadowMap.value=U.state.pointShadowMap,Ae.pointShadowMatrix.value=U.state.pointShadowMatrix),B.currentProgram=Le,B.uniformsList=null,Le}function qp(M){if(M.uniformsList===null){let L=M.currentProgram.getUniforms();M.uniformsList=Gs.seqWithValue(L.seq,M.uniforms)}return M.uniformsList}function Xp(M,L){let k=ye.get(M);k.outputColorSpace=L.outputColorSpace,k.batching=L.batching,k.batchingColor=L.batchingColor,k.instancing=L.instancing,k.instancingColor=L.instancingColor,k.instancingMorph=L.instancingMorph,k.skinning=L.skinning,k.morphTargets=L.morphTargets,k.morphNormals=L.morphNormals,k.morphColors=L.morphColors,k.morphTargetsCount=L.morphTargetsCount,k.numClippingPlanes=L.numClippingPlanes,k.numIntersection=L.numClipIntersection,k.vertexAlphas=L.vertexAlphas,k.vertexTangents=L.vertexTangents,k.toneMapping=L.toneMapping}function tx(M,L,k,B,U){L.isScene!==!0&&(L=we),Ge.resetTextureUnits();let Q=L.fog,le=B.isMeshStandardMaterial?L.environment:null,me=N===null?v.outputColorSpace:N.isXRRenderTarget===!0?N.texture.colorSpace:Ur,de=(B.isMeshStandardMaterial?Nt:Vt).get(B.envMap||le),Ie=B.vertexColors===!0&&!!k.attributes.color&&k.attributes.color.itemSize===4,Le=!!k.attributes.tangent&&(!!B.normalMap||B.anisotropy>0),Ae=!!k.morphAttributes.position,Qe=!!k.morphAttributes.normal,ft=!!k.morphAttributes.color,Pt=Fi;B.toneMapped&&(N===null||N.isXRRenderTarget===!0)&&(Pt=v.toneMapping);let xt=k.morphAttributes.position||k.morphAttributes.normal||k.morphAttributes.color,gt=xt!==void 0?xt.length:0,Ce=ye.get(B),Rt=h.state.lights;if(at===!0&&(q===!0||M!==E)){let cn=M===E&&B.id===S;re.setState(B,M,cn)}let ot=!1;B.version===Ce.__version?(Ce.needsLights&&Ce.lightsStateVersion!==Rt.state.version||Ce.outputColorSpace!==me||U.isBatchedMesh&&Ce.batching===!1||!U.isBatchedMesh&&Ce.batching===!0||U.isBatchedMesh&&Ce.batchingColor===!0&&U.colorTexture===null||U.isBatchedMesh&&Ce.batchingColor===!1&&U.colorTexture!==null||U.isInstancedMesh&&Ce.instancing===!1||!U.isInstancedMesh&&Ce.instancing===!0||U.isSkinnedMesh&&Ce.skinning===!1||!U.isSkinnedMesh&&Ce.skinning===!0||U.isInstancedMesh&&Ce.instancingColor===!0&&U.instanceColor===null||U.isInstancedMesh&&Ce.instancingColor===!1&&U.instanceColor!==null||U.isInstancedMesh&&Ce.instancingMorph===!0&&U.morphTexture===null||U.isInstancedMesh&&Ce.instancingMorph===!1&&U.morphTexture!==null||Ce.envMap!==de||B.fog===!0&&Ce.fog!==Q||Ce.numClippingPlanes!==void 0&&(Ce.numClippingPlanes!==re.numPlanes||Ce.numIntersection!==re.numIntersection)||Ce.vertexAlphas!==Ie||Ce.vertexTangents!==Le||Ce.morphTargets!==Ae||Ce.morphNormals!==Qe||Ce.morphColors!==ft||Ce.toneMapping!==Pt||Ce.morphTargetsCount!==gt)&&(ot=!0):(ot=!0,Ce.__version=B.version);let Cn=Ce.currentProgram;ot===!0&&(Cn=Ja(B,L,U));let us=!1,Pn=!1,mo=!1,Ct=Cn.getUniforms(),On=Ce.uniforms;if(_e.useProgram(Cn.program)&&(us=!0,Pn=!0,mo=!0),B.id!==S&&(S=B.id,Pn=!0),us||E!==M){_e.buffers.depth.getReversed()&&M.reversedDepth!==!0&&(M._reversedDepth=!0,M.updateProjectionMatrix()),Ct.setValue(R,"projectionMatrix",M.projectionMatrix),Ct.setValue(R,"viewMatrix",M.matrixWorldInverse);let gn=Ct.map.cameraPosition;gn!==void 0&&gn.setValue(R,pe.setFromMatrixPosition(M.matrixWorld)),Ne.logarithmicDepthBuffer&&Ct.setValue(R,"logDepthBufFC",2/(Math.log(M.far+1)/Math.LN2)),(B.isMeshPhongMaterial||B.isMeshToonMaterial||B.isMeshLambertMaterial||B.isMeshBasicMaterial||B.isMeshStandardMaterial||B.isShaderMaterial)&&Ct.setValue(R,"isOrthographic",M.isOrthographicCamera===!0),E!==M&&(E=M,Pn=!0,mo=!0)}if(U.isSkinnedMesh){Ct.setOptional(R,U,"bindMatrix"),Ct.setOptional(R,U,"bindMatrixInverse");let cn=U.skeleton;cn&&(cn.boneTexture===null&&cn.computeBoneTexture(),Ct.setValue(R,"boneTexture",cn.boneTexture,Ge))}U.isBatchedMesh&&(Ct.setOptional(R,U,"batchingTexture"),Ct.setValue(R,"batchingTexture",U._matricesTexture,Ge),Ct.setOptional(R,U,"batchingIdTexture"),Ct.setValue(R,"batchingIdTexture",U._indirectTexture,Ge),Ct.setOptional(R,U,"batchingColorTexture"),U._colorsTexture!==null&&Ct.setValue(R,"batchingColorTexture",U._colorsTexture,Ge));let Fn=k.morphAttributes;if((Fn.position!==void 0||Fn.normal!==void 0||Fn.color!==void 0)&&ee.update(U,k,Cn),(Pn||Ce.receiveShadow!==U.receiveShadow)&&(Ce.receiveShadow=U.receiveShadow,Ct.setValue(R,"receiveShadow",U.receiveShadow)),B.isMeshGouraudMaterial&&B.envMap!==null&&(On.envMap.value=de,On.flipEnvMap.value=de.isCubeTexture&&de.isRenderTargetTexture===!1?-1:1),B.isMeshStandardMaterial&&B.envMap===null&&L.environment!==null&&(On.envMapIntensity.value=L.environmentIntensity),Pn&&(Ct.setValue(R,"toneMappingExposure",v.toneMappingExposure),Ce.needsLights&&nx(On,mo),Q&&B.fog===!0&&Y.refreshFogUniforms(On,Q),Y.refreshMaterialUniforms(On,B,V,ie,h.state.transmissionRenderTarget[M.id]),Gs.upload(R,qp(Ce),On,Ge)),B.isShaderMaterial&&B.uniformsNeedUpdate===!0&&(Gs.upload(R,qp(Ce),On,Ge),B.uniformsNeedUpdate=!1),B.isSpriteMaterial&&Ct.setValue(R,"center",U.center),Ct.setValue(R,"modelViewMatrix",U.modelViewMatrix),Ct.setValue(R,"normalMatrix",U.normalMatrix),Ct.setValue(R,"modelMatrix",U.matrixWorld),B.isShaderMaterial||B.isRawShaderMaterial){let cn=B.uniformsGroups;for(let gn=0,eh=cn.length;gn<eh;gn++){let Ar=cn[gn];$e.update(Ar,Cn),$e.bind(Ar,Cn)}}return Cn}function nx(M,L){M.ambientLightColor.needsUpdate=L,M.lightProbe.needsUpdate=L,M.directionalLights.needsUpdate=L,M.directionalLightShadows.needsUpdate=L,M.pointLights.needsUpdate=L,M.pointLightShadows.needsUpdate=L,M.spotLights.needsUpdate=L,M.spotLightShadows.needsUpdate=L,M.rectAreaLights.needsUpdate=L,M.hemisphereLights.needsUpdate=L}function ix(M){return M.isMeshLambertMaterial||M.isMeshToonMaterial||M.isMeshPhongMaterial||M.isMeshStandardMaterial||M.isShadowMaterial||M.isShaderMaterial&&M.lights===!0}this.getActiveCubeFace=function(){return A},this.getActiveMipmapLevel=function(){return C},this.getRenderTarget=function(){return N},this.setRenderTargetTextures=function(M,L,k){let B=ye.get(M);B.__autoAllocateDepthBuffer=M.resolveDepthBuffer===!1,B.__autoAllocateDepthBuffer===!1&&(B.__useRenderToTexture=!1),ye.get(M.texture).__webglTexture=L,ye.get(M.depthTexture).__webglTexture=B.__autoAllocateDepthBuffer?void 0:k,B.__hasExternalTextures=!0},this.setRenderTargetFramebuffer=function(M,L){let k=ye.get(M);k.__webglFramebuffer=L,k.__useDefaultFramebuffer=L===void 0};let rx=R.createFramebuffer();this.setRenderTarget=function(M,L=0,k=0){N=M,A=L,C=k;let B=!0,U=null,Q=!1,le=!1;if(M){let de=ye.get(M);if(de.__useDefaultFramebuffer!==void 0)_e.bindFramebuffer(R.FRAMEBUFFER,null),B=!1;else if(de.__webglFramebuffer===void 0)Ge.setupRenderTarget(M);else if(de.__hasExternalTextures)Ge.rebindTextures(M,ye.get(M.texture).__webglTexture,ye.get(M.depthTexture).__webglTexture);else if(M.depthBuffer){let Ae=M.depthTexture;if(de.__boundDepthTexture!==Ae){if(Ae!==null&&ye.has(Ae)&&(M.width!==Ae.image.width||M.height!==Ae.image.height))throw new Error("WebGLRenderTarget: Attached DepthTexture is initialized to the incorrect size.");Ge.setupDepthRenderbuffer(M)}}let Ie=M.texture;(Ie.isData3DTexture||Ie.isDataArrayTexture||Ie.isCompressedArrayTexture)&&(le=!0);let Le=ye.get(M).__webglFramebuffer;M.isWebGLCubeRenderTarget?(Array.isArray(Le[L])?U=Le[L][k]:U=Le[L],Q=!0):M.samples>0&&Ge.useMultisampledRTT(M)===!1?U=ye.get(M).__webglMultisampledFramebuffer:Array.isArray(Le)?U=Le[k]:U=Le,P.copy(M.viewport),F.copy(M.scissor),z=M.scissorTest}else P.copy(Te).multiplyScalar(V).floor(),F.copy(Ke).multiplyScalar(V).floor(),z=yt;if(k!==0&&(U=rx),_e.bindFramebuffer(R.FRAMEBUFFER,U)&&B&&_e.drawBuffers(M,U),_e.viewport(P),_e.scissor(F),_e.setScissorTest(z),Q){let de=ye.get(M.texture);R.framebufferTexture2D(R.FRAMEBUFFER,R.COLOR_ATTACHMENT0,R.TEXTURE_CUBE_MAP_POSITIVE_X+L,de.__webglTexture,k)}else if(le){let de=L;for(let Ie=0;Ie<M.textures.length;Ie++){let Le=ye.get(M.textures[Ie]);R.framebufferTextureLayer(R.FRAMEBUFFER,R.COLOR_ATTACHMENT0+Ie,Le.__webglTexture,k,de)}}else if(M!==null&&k!==0){let de=ye.get(M.texture);R.framebufferTexture2D(R.FRAMEBUFFER,R.COLOR_ATTACHMENT0,R.TEXTURE_2D,de.__webglTexture,k)}S=-1},this.readRenderTargetPixels=function(M,L,k,B,U,Q,le,me=0){if(!(M&&M.isWebGLRenderTarget)){console.error("THREE.WebGLRenderer.readRenderTargetPixels: renderTarget is not THREE.WebGLRenderTarget.");return}let de=ye.get(M).__webglFramebuffer;if(M.isWebGLCubeRenderTarget&&le!==void 0&&(de=de[le]),de){_e.bindFramebuffer(R.FRAMEBUFFER,de);try{let Ie=M.textures[me],Le=Ie.format,Ae=Ie.type;if(!Ne.textureFormatReadable(Le)){console.error("THREE.WebGLRenderer.readRenderTargetPixels: renderTarget is not in RGBA or implementation defined format.");return}if(!Ne.textureTypeReadable(Ae)){console.error("THREE.WebGLRenderer.readRenderTargetPixels: renderTarget is not in UnsignedByteType or implementation defined type.");return}L>=0&&L<=M.width-B&&k>=0&&k<=M.height-U&&(M.textures.length>1&&R.readBuffer(R.COLOR_ATTACHMENT0+me),R.readPixels(L,k,B,U,Me.convert(Le),Me.convert(Ae),Q))}finally{let Ie=N!==null?ye.get(N).__webglFramebuffer:null;_e.bindFramebuffer(R.FRAMEBUFFER,Ie)}}},this.readRenderTargetPixelsAsync=async function(M,L,k,B,U,Q,le,me=0){if(!(M&&M.isWebGLRenderTarget))throw new Error("THREE.WebGLRenderer.readRenderTargetPixels: renderTarget is not THREE.WebGLRenderTarget.");let de=ye.get(M).__webglFramebuffer;if(M.isWebGLCubeRenderTarget&&le!==void 0&&(de=de[le]),de)if(L>=0&&L<=M.width-B&&k>=0&&k<=M.height-U){_e.bindFramebuffer(R.FRAMEBUFFER,de);let Ie=M.textures[me],Le=Ie.format,Ae=Ie.type;if(!Ne.textureFormatReadable(Le))throw new Error("THREE.WebGLRenderer.readRenderTargetPixelsAsync: renderTarget is not in RGBA or implementation defined format.");if(!Ne.textureTypeReadable(Ae))throw new Error("THREE.WebGLRenderer.readRenderTargetPixelsAsync: renderTarget is not in UnsignedByteType or implementation defined type.");let Qe=R.createBuffer();R.bindBuffer(R.PIXEL_PACK_BUFFER,Qe),R.bufferData(R.PIXEL_PACK_BUFFER,Q.byteLength,R.STREAM_READ),M.textures.length>1&&R.readBuffer(R.COLOR_ATTACHMENT0+me),R.readPixels(L,k,B,U,Me.convert(Le),Me.convert(Ae),0);let ft=N!==null?ye.get(N).__webglFramebuffer:null;_e.bindFramebuffer(R.FRAMEBUFFER,ft);let Pt=R.fenceSync(R.SYNC_GPU_COMMANDS_COMPLETE,0);return R.flush(),await dg(R,Pt,4),R.bindBuffer(R.PIXEL_PACK_BUFFER,Qe),R.getBufferSubData(R.PIXEL_PACK_BUFFER,0,Q),R.deleteBuffer(Qe),R.deleteSync(Pt),Q}else throw new Error("THREE.WebGLRenderer.readRenderTargetPixelsAsync: requested read bounds are out of range.")},this.copyFramebufferToTexture=function(M,L=null,k=0){let B=Math.pow(2,-k),U=Math.floor(M.image.width*B),Q=Math.floor(M.image.height*B),le=L!==null?L.x:0,me=L!==null?L.y:0;Ge.setTexture2D(M,0),R.copyTexSubImage2D(R.TEXTURE_2D,k,0,0,le,me,U,Q),_e.unbindTexture()};let sx=R.createFramebuffer(),ox=R.createFramebuffer();this.copyTextureToTexture=function(M,L,k=null,B=null,U=0,Q=null){Q===null&&(U!==0?(Is("WebGLRenderer: copyTextureToTexture function signature has changed to support src and dst mipmap levels."),Q=U,U=0):Q=0);let le,me,de,Ie,Le,Ae,Qe,ft,Pt,xt=M.isCompressedTexture?M.mipmaps[Q]:M.image;if(k!==null)le=k.max.x-k.min.x,me=k.max.y-k.min.y,de=k.isBox3?k.max.z-k.min.z:1,Ie=k.min.x,Le=k.min.y,Ae=k.isBox3?k.min.z:0;else{let Fn=Math.pow(2,-U);le=Math.floor(xt.width*Fn),me=Math.floor(xt.height*Fn),M.isDataArrayTexture?de=xt.depth:M.isData3DTexture?de=Math.floor(xt.depth*Fn):de=1,Ie=0,Le=0,Ae=0}B!==null?(Qe=B.x,ft=B.y,Pt=B.z):(Qe=0,ft=0,Pt=0);let gt=Me.convert(L.format),Ce=Me.convert(L.type),Rt;L.isData3DTexture?(Ge.setTexture3D(L,0),Rt=R.TEXTURE_3D):L.isDataArrayTexture||L.isCompressedArrayTexture?(Ge.setTexture2DArray(L,0),Rt=R.TEXTURE_2D_ARRAY):(Ge.setTexture2D(L,0),Rt=R.TEXTURE_2D),R.pixelStorei(R.UNPACK_FLIP_Y_WEBGL,L.flipY),R.pixelStorei(R.UNPACK_PREMULTIPLY_ALPHA_WEBGL,L.premultiplyAlpha),R.pixelStorei(R.UNPACK_ALIGNMENT,L.unpackAlignment);let ot=R.getParameter(R.UNPACK_ROW_LENGTH),Cn=R.getParameter(R.UNPACK_IMAGE_HEIGHT),us=R.getParameter(R.UNPACK_SKIP_PIXELS),Pn=R.getParameter(R.UNPACK_SKIP_ROWS),mo=R.getParameter(R.UNPACK_SKIP_IMAGES);R.pixelStorei(R.UNPACK_ROW_LENGTH,xt.width),R.pixelStorei(R.UNPACK_IMAGE_HEIGHT,xt.height),R.pixelStorei(R.UNPACK_SKIP_PIXELS,Ie),R.pixelStorei(R.UNPACK_SKIP_ROWS,Le),R.pixelStorei(R.UNPACK_SKIP_IMAGES,Ae);let Ct=M.isDataArrayTexture||M.isData3DTexture,On=L.isDataArrayTexture||L.isData3DTexture;if(M.isDepthTexture){let Fn=ye.get(M),cn=ye.get(L),gn=ye.get(Fn.__renderTarget),eh=ye.get(cn.__renderTarget);_e.bindFramebuffer(R.READ_FRAMEBUFFER,gn.__webglFramebuffer),_e.bindFramebuffer(R.DRAW_FRAMEBUFFER,eh.__webglFramebuffer);for(let Ar=0;Ar<de;Ar++)Ct&&(R.framebufferTextureLayer(R.READ_FRAMEBUFFER,R.COLOR_ATTACHMENT0,ye.get(M).__webglTexture,U,Ae+Ar),R.framebufferTextureLayer(R.DRAW_FRAMEBUFFER,R.COLOR_ATTACHMENT0,ye.get(L).__webglTexture,Q,Pt+Ar)),R.blitFramebuffer(Ie,Le,le,me,Qe,ft,le,me,R.DEPTH_BUFFER_BIT,R.NEAREST);_e.bindFramebuffer(R.READ_FRAMEBUFFER,null),_e.bindFramebuffer(R.DRAW_FRAMEBUFFER,null)}else if(U!==0||M.isRenderTargetTexture||ye.has(M)){let Fn=ye.get(M),cn=ye.get(L);_e.bindFramebuffer(R.READ_FRAMEBUFFER,sx),_e.bindFramebuffer(R.DRAW_FRAMEBUFFER,ox);for(let gn=0;gn<de;gn++)Ct?R.framebufferTextureLayer(R.READ_FRAMEBUFFER,R.COLOR_ATTACHMENT0,Fn.__webglTexture,U,Ae+gn):R.framebufferTexture2D(R.READ_FRAMEBUFFER,R.COLOR_ATTACHMENT0,R.TEXTURE_2D,Fn.__webglTexture,U),On?R.framebufferTextureLayer(R.DRAW_FRAMEBUFFER,R.COLOR_ATTACHMENT0,cn.__webglTexture,Q,Pt+gn):R.framebufferTexture2D(R.DRAW_FRAMEBUFFER,R.COLOR_ATTACHMENT0,R.TEXTURE_2D,cn.__webglTexture,Q),U!==0?R.blitFramebuffer(Ie,Le,le,me,Qe,ft,le,me,R.COLOR_BUFFER_BIT,R.NEAREST):On?R.copyTexSubImage3D(Rt,Q,Qe,ft,Pt+gn,Ie,Le,le,me):R.copyTexSubImage2D(Rt,Q,Qe,ft,Ie,Le,le,me);_e.bindFramebuffer(R.READ_FRAMEBUFFER,null),_e.bindFramebuffer(R.DRAW_FRAMEBUFFER,null)}else On?M.isDataTexture||M.isData3DTexture?R.texSubImage3D(Rt,Q,Qe,ft,Pt,le,me,de,gt,Ce,xt.data):L.isCompressedArrayTexture?R.compressedTexSubImage3D(Rt,Q,Qe,ft,Pt,le,me,de,gt,xt.data):R.texSubImage3D(Rt,Q,Qe,ft,Pt,le,me,de,gt,Ce,xt):M.isDataTexture?R.texSubImage2D(R.TEXTURE_2D,Q,Qe,ft,le,me,gt,Ce,xt.data):M.isCompressedTexture?R.compressedTexSubImage2D(R.TEXTURE_2D,Q,Qe,ft,xt.width,xt.height,gt,xt.data):R.texSubImage2D(R.TEXTURE_2D,Q,Qe,ft,le,me,gt,Ce,xt);R.pixelStorei(R.UNPACK_ROW_LENGTH,ot),R.pixelStorei(R.UNPACK_IMAGE_HEIGHT,Cn),R.pixelStorei(R.UNPACK_SKIP_PIXELS,us),R.pixelStorei(R.UNPACK_SKIP_ROWS,Pn),R.pixelStorei(R.UNPACK_SKIP_IMAGES,mo),Q===0&&L.generateMipmaps&&R.generateMipmap(Rt),_e.unbindTexture()},this.initRenderTarget=function(M){ye.get(M).__webglFramebuffer===void 0&&Ge.setupRenderTarget(M)},this.initTexture=function(M){M.isCubeTexture?Ge.setTextureCube(M,0):M.isData3DTexture?Ge.setTexture3D(M,0):M.isDataArrayTexture||M.isCompressedArrayTexture?Ge.setTexture2DArray(M,0):Ge.setTexture2D(M,0),_e.unbindTexture()},this.resetState=function(){A=0,C=0,N=null,_e.reset(),ce.reset()},typeof __THREE_DEVTOOLS__<"u"&&__THREE_DEVTOOLS__.dispatchEvent(new CustomEvent("observe",{detail:this}))}get coordinateSystem(){return Jn}get outputColorSpace(){return this._outputColorSpace}set outputColorSpace(e){this._outputColorSpace=e;let t=this.getContext();t.drawingBufferColorSpace=rt._getDrawingBufferColorSpace(e),t.unpackColorSpace=rt._getUnpackColorSpace()}};var ov=fx(iv(),1);var rv={$schema:"https://json-schema.org/draft/2020-12/schema",$id:"urn:hcp:study-snapshot:1",title:"HCP static study capture v1",type:"object",additionalProperties:!1,required:["schema","version","capture","frame","bindings","particles","source"],properties:{schema:{const:"hcp-study-snapshot"},version:{const:1},numerics:{type:"object",additionalProperties:!1,required:["profile","storage_bits","body_fraction_bits","field_fraction_bits"],properties:{profile:{enum:["legacy_f32","retained_f32","trial_f64"]},storage_bits:{enum:[32,64]},body_fraction_bits:{type:"integer",minimum:0,maximum:52},field_fraction_bits:{type:"integer",minimum:0,maximum:52},position_projection:{const:"composed_frames"}},oneOf:[{properties:{profile:{const:"legacy_f32"},storage_bits:{const:32},body_fraction_bits:{const:23},field_fraction_bits:{const:23}}},{properties:{profile:{const:"retained_f32"},storage_bits:{const:32},body_fraction_bits:{const:22},field_fraction_bits:{const:23}}},{properties:{profile:{const:"trial_f64"},storage_bits:{const:64}}}]},response_trace:{type:"object",additionalProperties:!1,required:["status","generation","tick","frame","work_limit","work_required","work_used","readback_bytes","capacity","count","packets","rows"],properties:{status:{enum:["ok","budget_refused","unavailable"]},generation:{anyOf:[{$ref:"#/$defs/decimal"},{type:"null"}]},tick:{$ref:"#/$defs/decimal"},frame:{$ref:"#/$defs/point"},work_limit:{$ref:"#/$defs/decimal"},work_required:{$ref:"#/$defs/decimal"},work_used:{$ref:"#/$defs/decimal"},readback_bytes:{$ref:"#/$defs/decimal"},capacity:{$ref:"#/$defs/decimal"},count:{$ref:"#/$defs/decimal"},connector_work:{$ref:"#/$defs/decimal"},packets:{type:"array",items:{type:"object",additionalProperties:!1,required:["slot","comparison"],properties:{slot:{type:"integer",minimum:0},comparison:{$ref:"#/$defs/decimal"}}}},rows:{type:"array",items:{type:"object",additionalProperties:!1,required:["body","child","parent","kind","numerator","denominator","delta","recipient","body_mass","source_mass","production_eligible","extraction_valid"],properties:{body:{$ref:"#/$defs/nativeRecord"},child:{type:"integer",minimum:0},parent:{type:"integer",minimum:0},kind:{enum:["local","inherited","scoped_inherited","preferred_point","pinned_point"]},numerator:{$ref:"#/$defs/decimal"},denominator:{$ref:"#/$defs/decimal"},delta:{$ref:"#/$defs/extractedPoint"},recipient:{$ref:"#/$defs/extractedPoint"},body_mass:{type:["number","null"]},source_mass:{type:["number","null"]},production_eligible:{type:"boolean"},extraction_valid:{type:"boolean"}}}}}},intent:{type:"object",additionalProperties:!1,required:["status","gravity","generation","tick","frame","work_limit","work_required","work_used","readback_bytes","rows"],properties:{status:{enum:["ok","budget_refused","unavailable"]},gravity:{type:"number",minimum:0},generation:{anyOf:[{$ref:"#/$defs/decimal"},{type:"null"}]},tick:{$ref:"#/$defs/decimal"},frame:{$ref:"#/$defs/point"},work_limit:{$ref:"#/$defs/decimal"},work_required:{$ref:"#/$defs/decimal"},work_used:{$ref:"#/$defs/decimal"},readback_bytes:{$ref:"#/$defs/decimal"},rows:{type:"array",items:{type:"object",additionalProperties:!1,required:["slot","status","relative","position"],properties:{slot:{type:"integer",minimum:0},status:{type:"integer",minimum:0,maximum:3},relative:{anyOf:[{$ref:"#/$defs/point"},{type:"null"}]},position:{anyOf:[{$ref:"#/$defs/point"},{type:"null"}]}}}}}},capture:{type:"object",additionalProperties:!1,required:["session","study","generation","tick","phase","label"],properties:{session:{$ref:"#/$defs/uuid"},study:{$ref:"#/$defs/uuid"},generation:{$ref:"#/$defs/uuid"},tick:{$ref:"#/$defs/decimal"},phase:{enum:["published_seeded","post_tick"]},label:{type:"string"}}},frame:{type:"object",additionalProperties:!1,required:["coordinates","units","reference","camera_target","target_kind","focal_fields"],properties:{coordinates:{const:"reference_local"},units:{const:"operative_model_units"},reference:{$ref:"#/$defs/point"},camera_target:{$ref:"#/$defs/point"},target_kind:{enum:["legacy_origin","captured_focal_centroid"]},focal_fields:{type:"array",items:{type:"object",additionalProperties:!1,required:["kind","value","position","mass"],properties:{kind:{enum:["sibling_definition","parent_value","membership"]},value:{type:"string",minLength:1},level_node:{type:"integer",minimum:0},use:{type:"string",minLength:1},position:{$ref:"#/$defs/point"},mass:{type:"number",exclusiveMinimum:0}}}}}},bindings:{type:"array",minItems:1,items:{type:"object",additionalProperties:!1,required:["id","parent","role","units","level"],properties:{id:{type:"integer",minimum:0},parent:{type:"integer",minimum:-1},role:{enum:["root","primary_step","secondary_compression","naming_equivalent"]},units:{type:"number",exclusiveMinimum:0},level:{type:"integer",minimum:0}}}},particles:{type:"array",items:{type:"object",additionalProperties:!1,required:["id","definition","slot","position","exact_mass","binding","level","exposure","aggregate","label"],properties:{id:{type:"string",minLength:1},definition:{type:"string",minLength:1},slot:{type:"integer",minimum:0},position:{$ref:"#/$defs/point"},radius:{type:["number","null"],minimum:0},mass:{type:["number","null"],minimum:0},exact_mass:{$ref:"#/$defs/decimal"},binding:{type:"integer",minimum:0},level:{type:"integer",minimum:0},exposure:{enum:["aggregate","parts","standalone"]},aggregate:{type:"string",minLength:1},label:{type:"string"}}}},execution:{type:"object",additionalProperties:!1,required:["backend","mode","completed_tick","prepared_generation","body_records","comparisons"],properties:{backend:{enum:["native_cpu","native_cuda"]},mode:{enum:["flat","installed_hierarchy"]},completed_tick:{$ref:"#/$defs/decimal"},prepared_generation:{anyOf:[{$ref:"#/$defs/decimal"},{type:"null"}]},body_records:{type:"array",items:{$ref:"#/$defs/nativeRecord"}},comparisons:{type:"array",items:{type:"object",additionalProperties:!1,required:["comparison","field","level","calculation_bits","storage_bits","fraction_bits"],properties:{comparison:{$ref:"#/$defs/decimal"},field:{$ref:"#/$defs/nativeRecord"},level:{type:"integer",minimum:0},calculation_bits:{enum:[32,64]},storage_bits:{enum:[32,64]},fraction_bits:{type:"integer",minimum:0,maximum:52}}}}}},source:{type:"object"}},$defs:{extractedPoint:{type:"array",items:{type:["number","null"]},minItems:3,maxItems:3},nativeRecord:{type:"object",additionalProperties:!1,required:["context","incarnation","address","record"],properties:{context:{$ref:"#/$defs/decimal"},incarnation:{$ref:"#/$defs/decimal"},address:{type:"integer",minimum:0},record:{type:"integer",minimum:0}}},uuid:{type:"string",pattern:"^[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}$",not:{const:"00000000-0000-0000-0000-000000000000"}},decimal:{type:"string",pattern:"^(0|[1-9][0-9]*)$"},point:{type:"array",items:{type:"number"},minItems:3,maxItems:3}}};var sv=new ov.default({allErrors:!0,strict:!0}).compile(rv),II=(1n<<64n)-1n;function Xe(n,e){if(!n)throw new Error(e)}function Yt(n){Xe(BigInt(n)<=II,"Exact integer exceeds uint64 range.")}function av(n){Xe(sv(n),`Unsupported or malformed snapshot: ${sv.errors?.slice(0,3).map(g=>`${g.instancePath||"/"} ${g.message}`).join("; ")}`);let{capture:e,bindings:t,particles:i,frame:r}=n;if(Yt(e.tick),n.execution){let g=n.execution;Xe(g.completed_tick===e.tick,"Native completed tick disagrees with capture."),Yt(g.completed_tick),g.prepared_generation!==null&&Yt(g.prepared_generation);let m=new Set,h=new Set,y=new Set,x=v=>(Yt(v.context),Yt(v.incarnation),Xe(BigInt(v.context)>0n&&BigInt(v.incarnation)>0n,"Missing native record identity."),`${v.context}:${v.incarnation}:${v.address}:${v.record}`);for(let v of g.body_records)x(v),Xe(!m.has(v.record),"Duplicate native body record."),m.add(v.record);g.prepared_generation!==null&&Xe(m.size===i.length&&i.every(v=>m.has(v.slot)),"Incomplete native occurrence mapping.");for(let v of g.comparisons){Yt(v.comparison);let w=x(v.field);Xe(!h.has(v.comparison)&&!y.has(w),"Duplicate native comparison identity."),h.add(v.comparison),y.add(w)}if(Xe(g.mode==="installed_hierarchy"==g.comparisons.length>0,"Hierarchy mode disagrees with comparison metadata."),g.mode==="installed_hierarchy"){let v=n.numerics;Xe(["trial_f64","retained_f32"].includes(v?.profile)&&g.prepared_generation!==null&&g.comparisons.every(w=>w.calculation_bits===v.storage_bits&&w.storage_bits===v.storage_bits&&(v.profile==="trial_f64"||w.fraction_bits===23)),"Missing or inconsistent hierarchy precision/generation.")}}if(Xe(e.tick==="0"==(e.phase==="published_seeded"),"Tick and capture phase disagree."),n.intent){let g=n.intent,m=n.execution;for(let h of["tick","work_limit","work_required","work_used","readback_bytes"])Yt(g[h]);if(g.generation!==null?Yt(g.generation):Xe(m?.mode==="flat"&&g.status==="unavailable"&&g.work_required==="0","Unprepared execution cannot supply candidate results."),Xe(m&&g.generation===m.prepared_generation&&g.tick===e.tick&&g.frame.every((h,y)=>Number.isFinite(h)&&h===r.reference[y]),"Candidate frame/generation/tick mismatch."),Xe(Number.isFinite(g.gravity),"Invalid candidate gravity."),g.status==="ok"){Xe(m.mode==="installed_hierarchy"&&BigInt(g.work_used)===BigInt(g.work_required)&&BigInt(g.work_used)<=BigInt(g.work_limit),"Invalid candidate work metadata.");let h=new Set,y=new Set(i.map(x=>x.slot));for(let x of g.rows)Xe(!h.has(x.slot)&&y.has(x.slot),"Invalid candidate occurrence mapping."),h.add(x.slot),Xe(x.status===1?Array.isArray(x.position)&&Array.isArray(x.relative)&&[...x.position,...x.relative].every(Number.isFinite):x.position===null&&x.relative===null,"Unsupported candidate coordinates must be unavailable.");Xe(h.size===i.length,"Incomplete candidate mapping.")}else Xe(g.rows.length===0&&g.work_used==="0"&&g.readback_bytes==="0","Failed candidate observation contains results.")}if(n.response_trace){let g=n.response_trace,m=n.execution;for(let h of["tick","work_limit","work_required","work_used","readback_bytes","capacity","count"])Yt(g[h]);if(g.generation!==null&&Yt(g.generation),Xe(m&&g.generation===m.prepared_generation&&g.tick===e.tick&&g.frame.every((h,y)=>Number.isFinite(h)&&h===r.reference[y]),"Response frame/generation/tick mismatch."),g.status==="ok"){let h=BigInt(g.count),y=BigInt(g.capacity),x=BigInt(g.work_required),v=1n+h+16n*y;g.connector_work!==void 0&&Yt(g.connector_work);let w=g.connector_work===void 0?x-v:BigInt(g.connector_work),A=w===0n||h>0n&&w>=8n*h&&w%(2n*h)===0n&&g.rows.some(S=>S.kind==="preferred_point"||S.kind==="pinned_point");Xe(m.mode==="installed_hierarchy"&&g.generation!==null&&h===BigInt(g.rows.length)&&h<=y&&A&&x===v+w&&BigInt(g.work_used)===x&&x<=BigInt(g.work_limit)&&BigInt(g.readback_bytes)===112n*y,"Invalid response shape/work metadata.");let C=new Map,N=new Set;for(let S of g.packets)Yt(S.comparison),Xe(!C.has(S.slot)&&!N.has(S.comparison)&&m.comparisons.some(E=>E.comparison===S.comparison),"Invalid response packet mapping."),C.set(S.slot,S.comparison),N.add(S.comparison);Xe(C.size===m.comparisons.length,"Incomplete response packet mapping.");for(let S of g.rows){Yt(S.numerator),Yt(S.denominator),Yt(S.body.context),Yt(S.body.incarnation);let E=S.kind==="preferred_point"||S.kind==="pinned_point",P=S.kind==="local"||E;Xe(m.body_records.some(z=>Object.keys(z).every(G=>z[G]===S.body[G]))&&C.has(S.child)&&C.has(S.parent)&&(!P||S.child===S.parent)&&(!E||n.numerics?.profile==="retained_f32")&&(S.kind!=="scoped_inherited"||S.child!==S.parent),"Invalid response recipient/path mapping.");let F=[...S.delta,...S.recipient,S.body_mass,S.source_mass];Xe(F.every(z=>z===null||Number.isFinite(z))&&(!S.extraction_valid||F.every(Number.isFinite)),"Invalid response extraction values.")}}else Xe(g.rows.length===0&&g.packets.length===0&&g.work_used==="0"&&g.readback_bytes==="0"&&g.capacity==="0"&&g.count==="0"&&g.connector_work===void 0&&(g.status!=="unavailable"||g.work_required==="0")&&(g.generation!==null||m.mode==="flat"&&g.status==="unavailable"),"Failed response observation contains results.")}t.forEach((g,m)=>{Xe(g.id===m,"Binding IDs must be contiguous and ordered."),m===0?Xe(g.role==="root"&&g.parent===-1&&g.level===0,"Invalid conceptual root."):(Xe(g.role!=="root"&&g.parent>=0&&g.parent<m,"Invalid binding ancestry."),Xe(g.level===t[g.parent].level+(g.role==="primary_step"?1:0),"Conceptual level disagrees with explicit roles."),g.role!=="primary_step"&&Xe(g.units===t[g.parent].units,"Compression/naming must inherit units."))});let s=n.numerics,o=s?.profile==="trial_f64",a=s?.position_projection==="composed_frames";Xe(!a||s.profile==="retained_f32","Composed positions require retained FP32 storage.");let c=s?.profile==="retained_f32"&&(a||n.source.kind==="retained_warm_to_active"&&n.source.profile==="retained-composed"),l=g=>Number.isFinite(g)&&(o||Math.fround(g)===g),u=new Set,d=new Set;for(let g of i)Xe(!u.has(g.id)&&!d.has(g.slot),"Duplicate particle identity or slot."),u.add(g.id),d.add(g.slot),Xe(g.id.startsWith(`${e.study}/`)&&g.aggregate.startsWith(`${e.study}/`),"Mixed study occurrence identities."),Xe(t[g.binding]&&g.level===t[g.binding].level,"Missing or inconsistent conceptual binding."),Xe(g.position.every(c?Number.isFinite:l)&&[g.radius,g.mass].every(m=>m==null||l(m)),"Particle scalars must preserve the declared native representation."),Yt(g.exact_mass);let f=new Set,p=0,_=[0,0,0];for(let g of r.focal_fields){if(g.level_node!==void 0){let y=t[g.level_node];Xe(y&&(y.role==="root"||y.role==="primary_step"),"Focal level must reference a root or primary binding.")}let m=JSON.stringify([g.kind,g.value,g.level_node??null,g.use??""]);Xe(!f.has(m),"Duplicate focal field."),f.add(m),p||(_=[...g.position]);let h=p+g.mass;_=_.map((y,x)=>y+(g.position[x]-y)*(g.mass/h)),p=h}return p||(_=r.reference.map(g=>-g)),Xe(r.target_kind===(p?"captured_focal_centroid":"legacy_origin"),"Focal target kind disagrees with selected fields."),Xe(_.every((g,m)=>Number.isFinite(g)&&Math.abs(g-r.camera_target[m])<=1e-12*Math.max(1,Math.abs(g))),"Camera target disagrees with captured focal fields."),n}function cv(n,e){let t=n.intent;if(!t)return{"Field intent":"Not requested"};if(t.status!=="ok")return{"Field intent":t.status==="budget_refused"?"Observation budget refused":"Observation unavailable"};let i=t.rows.find(r=>r.slot===e.slot);return{"Field intent":["Absent","Supported","Unresolved coincidence","Unsupported"][i.status],"Intent gravity":t.gravity,"Intent local position":i.position?.join(", ")??"Unavailable","Intent relative offset":i.relative?.join(", ")??"Unavailable"}}function lv(n){let e=new Map;for(let t of n.particles){e.has(t.level)||e.set(t.level,{min:null,max:null,known:0,unknown:0,total:0});let i=e.get(t.level);++i.total,t.mass==null?++i.unknown:(i.min=i.min===null?t.mass:Math.min(i.min,t.mass),i.max=i.max===null?t.mass:Math.max(i.max,t.mass),++i.known)}return e}var Uu=[[70,100,170],[32,139,163],[108,190,122],[250,225,70]];function uv(n){let e=Math.max(0,Math.min(1,n))*(Uu.length-1),t=Math.min(Uu.length-2,Math.floor(e)),i=e-t;return"#"+Uu[t].map((r,s)=>Math.round(r+(Uu[t+1][s]-r)*i).toString(16).padStart(2,"0")).join("")}function Ou(n,e){return n==null?"#9ba4b4":uv(e.min===e.max?.5:(n-e.min)/(e.max-e.min))}function hv(n,e=new Map){let t=new Map;for(let{id:r,level:s}of n)t.has(s)||t.set(s,new Set),t.get(s).add(r);let i=new Map;for(let[r,s]of t){let o=e.get(r),a=[...s];o?.size===a.length&&a.every(c=>o.has(c))?i.set(r,o):i.set(r,new Map(a.map((c,l)=>[c,uv(a.length===1?.5:l/(a.length-1))])))}return i.size===e.size&&[...i].every(([r,s])=>s===e.get(r))?e:i}function dv(n,{level:e="",exposure:t="",text:i=""}={}){let r=i.toLocaleLowerCase(),s=n.particles.filter(o=>(e===""||o.level===Number(e))&&(!t||o.exposure===t)&&(!r||`${o.id} ${o.definition} ${o.label}`.toLocaleLowerCase().includes(r)));return{matched:s,drawable:s,points:s.filter(o=>!(o.radius>0)).length}}function Fu(n){if(!n.length)return{centre:[0,0,0],radius:1};let e=[1/0,1/0,1/0],t=[-1/0,-1/0,-1/0];for(let r of n)for(let s=0;s<3;++s)e[s]=Math.min(e[s],r.position[s]-(r.radius??0)),t[s]=Math.max(t[s],r.position[s]+(r.radius??0));let i=e.map((r,s)=>r+(t[s]-r)/2);return{centre:i,radius:Math.max(...t.map((r,s)=>r-i[s]))}}function fv(n,e){let t=n?.capture,i=e.capture;return!t||t.session!==i.session||t.study!==i.study?"replace":t.generation===i.generation&&t.tick===i.tick&&JSON.stringify(n.intent??null)===JSON.stringify(e.intent??null)?"same":"update"}var DI=100,xp=1e3;function ku(n,e=xp){let t=Math.round(Number(n));return n===""||n===null||!Number.isFinite(t)?e:Math.min(36e5,Math.max(DI,t))}var ao=(n,e)=>e.map((t,i)=>t-n[i]),pv=n=>`${n.lastModified}:${n.size}`,mv=(n,e)=>n.find(t=>t.id===e)??null;function gv({paused:n,error:e,missing:t,hasCapture:i,idleMs:r,intervalMs:s}){return n?"PAUSED":e?"ERROR":!i||t?"WAITING":r>Math.max(1e4,10*s)?"NO CHANGE":"LIVE"}var _v={type:"change"},Sp={type:"start"},vv={type:"end"},Bu=new Li,yv=new Bn,NI=Math.cos(70*sa.DEG2RAD),zt=new D,wn=2*Math.PI,mt={NONE:-1,ROTATE:0,DOLLY:1,PAN:2,TOUCH_ROTATE:3,TOUCH_PAN:4,TOUCH_DOLLY_PAN:5,TOUCH_DOLLY_ROTATE:6},bp=1e-6,zu=class extends Jo{constructor(e,t=null){super(e,t),this.state=mt.NONE,this.target=new D,this.cursor=new D,this.minDistance=0,this.maxDistance=1/0,this.minZoom=0,this.maxZoom=1/0,this.minTargetRadius=0,this.maxTargetRadius=1/0,this.minPolarAngle=0,this.maxPolarAngle=Math.PI,this.minAzimuthAngle=-1/0,this.maxAzimuthAngle=1/0,this.enableDamping=!1,this.dampingFactor=.05,this.enableZoom=!0,this.zoomSpeed=1,this.enableRotate=!0,this.rotateSpeed=1,this.keyRotateSpeed=1,this.enablePan=!0,this.panSpeed=1,this.screenSpacePanning=!0,this.keyPanSpeed=7,this.zoomToCursor=!1,this.autoRotate=!1,this.autoRotateSpeed=2,this.keys={LEFT:"ArrowLeft",UP:"ArrowUp",RIGHT:"ArrowRight",BOTTOM:"ArrowDown"},this.mouseButtons={LEFT:or.ROTATE,MIDDLE:or.DOLLY,RIGHT:or.PAN},this.touches={ONE:ar.ROTATE,TWO:ar.DOLLY_PAN},this.target0=this.target.clone(),this.position0=this.object.position.clone(),this.zoom0=this.object.zoom,this._domElementKeyEvents=null,this._lastPosition=new D,this._lastQuaternion=new yn,this._lastTargetPosition=new D,this._quat=new yn().setFromUnitVectors(e.up,new D(0,1,0)),this._quatInverse=this._quat.clone().invert(),this._spherical=new Fs,this._sphericalDelta=new Fs,this._scale=1,this._panOffset=new D,this._rotateStart=new Re,this._rotateEnd=new Re,this._rotateDelta=new Re,this._panStart=new Re,this._panEnd=new Re,this._panDelta=new Re,this._dollyStart=new Re,this._dollyEnd=new Re,this._dollyDelta=new Re,this._dollyDirection=new D,this._mouse=new Re,this._performCursorZoom=!1,this._pointers=[],this._pointerPositions={},this._controlActive=!1,this._onPointerMove=UI.bind(this),this._onPointerDown=LI.bind(this),this._onPointerUp=OI.bind(this),this._onContextMenu=HI.bind(this),this._onMouseWheel=BI.bind(this),this._onKeyDown=zI.bind(this),this._onTouchStart=VI.bind(this),this._onTouchMove=$I.bind(this),this._onMouseDown=FI.bind(this),this._onMouseMove=kI.bind(this),this._interceptControlDown=GI.bind(this),this._interceptControlUp=WI.bind(this),this.domElement!==null&&this.connect(this.domElement),this.update()}connect(e){super.connect(e),this.domElement.addEventListener("pointerdown",this._onPointerDown),this.domElement.addEventListener("pointercancel",this._onPointerUp),this.domElement.addEventListener("contextmenu",this._onContextMenu),this.domElement.addEventListener("wheel",this._onMouseWheel,{passive:!1}),this.domElement.getRootNode().addEventListener("keydown",this._interceptControlDown,{passive:!0,capture:!0}),this.domElement.style.touchAction="none"}disconnect(){this.domElement.removeEventListener("pointerdown",this._onPointerDown),this.domElement.removeEventListener("pointermove",this._onPointerMove),this.domElement.removeEventListener("pointerup",this._onPointerUp),this.domElement.removeEventListener("pointercancel",this._onPointerUp),this.domElement.removeEventListener("wheel",this._onMouseWheel),this.domElement.removeEventListener("contextmenu",this._onContextMenu),this.stopListenToKeyEvents(),this.domElement.getRootNode().removeEventListener("keydown",this._interceptControlDown,{capture:!0}),this.domElement.style.touchAction="auto"}dispose(){this.disconnect()}getPolarAngle(){return this._spherical.phi}getAzimuthalAngle(){return this._spherical.theta}getDistance(){return this.object.position.distanceTo(this.target)}listenToKeyEvents(e){e.addEventListener("keydown",this._onKeyDown),this._domElementKeyEvents=e}stopListenToKeyEvents(){this._domElementKeyEvents!==null&&(this._domElementKeyEvents.removeEventListener("keydown",this._onKeyDown),this._domElementKeyEvents=null)}saveState(){this.target0.copy(this.target),this.position0.copy(this.object.position),this.zoom0=this.object.zoom}reset(){this.target.copy(this.target0),this.object.position.copy(this.position0),this.object.zoom=this.zoom0,this.object.updateProjectionMatrix(),this.dispatchEvent(_v),this.update(),this.state=mt.NONE}update(e=null){let t=this.object.position;zt.copy(t).sub(this.target),zt.applyQuaternion(this._quat),this._spherical.setFromVector3(zt),this.autoRotate&&this.state===mt.NONE&&this._rotateLeft(this._getAutoRotationAngle(e)),this.enableDamping?(this._spherical.theta+=this._sphericalDelta.theta*this.dampingFactor,this._spherical.phi+=this._sphericalDelta.phi*this.dampingFactor):(this._spherical.theta+=this._sphericalDelta.theta,this._spherical.phi+=this._sphericalDelta.phi);let i=this.minAzimuthAngle,r=this.maxAzimuthAngle;isFinite(i)&&isFinite(r)&&(i<-Math.PI?i+=wn:i>Math.PI&&(i-=wn),r<-Math.PI?r+=wn:r>Math.PI&&(r-=wn),i<=r?this._spherical.theta=Math.max(i,Math.min(r,this._spherical.theta)):this._spherical.theta=this._spherical.theta>(i+r)/2?Math.max(i,this._spherical.theta):Math.min(r,this._spherical.theta)),this._spherical.phi=Math.max(this.minPolarAngle,Math.min(this.maxPolarAngle,this._spherical.phi)),this._spherical.makeSafe(),this.enableDamping===!0?this.target.addScaledVector(this._panOffset,this.dampingFactor):this.target.add(this._panOffset),this.target.sub(this.cursor),this.target.clampLength(this.minTargetRadius,this.maxTargetRadius),this.target.add(this.cursor);let s=!1;if(this.zoomToCursor&&this._performCursorZoom||this.object.isOrthographicCamera)this._spherical.radius=this._clampDistance(this._spherical.radius);else{let o=this._spherical.radius;this._spherical.radius=this._clampDistance(this._spherical.radius*this._scale),s=o!=this._spherical.radius}if(zt.setFromSpherical(this._spherical),zt.applyQuaternion(this._quatInverse),t.copy(this.target).add(zt),this.object.lookAt(this.target),this.enableDamping===!0?(this._sphericalDelta.theta*=1-this.dampingFactor,this._sphericalDelta.phi*=1-this.dampingFactor,this._panOffset.multiplyScalar(1-this.dampingFactor)):(this._sphericalDelta.set(0,0,0),this._panOffset.set(0,0,0)),this.zoomToCursor&&this._performCursorZoom){let o=null;if(this.object.isPerspectiveCamera){let a=zt.length();o=this._clampDistance(a*this._scale);let c=a-o;this.object.position.addScaledVector(this._dollyDirection,c),this.object.updateMatrixWorld(),s=!!c}else if(this.object.isOrthographicCamera){let a=new D(this._mouse.x,this._mouse.y,0);a.unproject(this.object);let c=this.object.zoom;this.object.zoom=Math.max(this.minZoom,Math.min(this.maxZoom,this.object.zoom/this._scale)),this.object.updateProjectionMatrix(),s=c!==this.object.zoom;let l=new D(this._mouse.x,this._mouse.y,0);l.unproject(this.object),this.object.position.sub(l).add(a),this.object.updateMatrixWorld(),o=zt.length()}else console.warn("WARNING: OrbitControls.js encountered an unknown camera type - zoom to cursor disabled."),this.zoomToCursor=!1;o!==null&&(this.screenSpacePanning?this.target.set(0,0,-1).transformDirection(this.object.matrix).multiplyScalar(o).add(this.object.position):(Bu.origin.copy(this.object.position),Bu.direction.set(0,0,-1).transformDirection(this.object.matrix),Math.abs(this.object.up.dot(Bu.direction))<NI?this.object.lookAt(this.target):(yv.setFromNormalAndCoplanarPoint(this.object.up,this.target),Bu.intersectPlane(yv,this.target))))}else if(this.object.isOrthographicCamera){let o=this.object.zoom;this.object.zoom=Math.max(this.minZoom,Math.min(this.maxZoom,this.object.zoom/this._scale)),o!==this.object.zoom&&(this.object.updateProjectionMatrix(),s=!0)}return this._scale=1,this._performCursorZoom=!1,s||this._lastPosition.distanceToSquared(this.object.position)>bp||8*(1-this._lastQuaternion.dot(this.object.quaternion))>bp||this._lastTargetPosition.distanceToSquared(this.target)>bp?(this.dispatchEvent(_v),this._lastPosition.copy(this.object.position),this._lastQuaternion.copy(this.object.quaternion),this._lastTargetPosition.copy(this.target),!0):!1}_getAutoRotationAngle(e){return e!==null?wn/60*this.autoRotateSpeed*e:wn/60/60*this.autoRotateSpeed}_getZoomScale(e){let t=Math.abs(e*.01);return Math.pow(.95,this.zoomSpeed*t)}_rotateLeft(e){this._sphericalDelta.theta-=e}_rotateUp(e){this._sphericalDelta.phi-=e}_panLeft(e,t){zt.setFromMatrixColumn(t,0),zt.multiplyScalar(-e),this._panOffset.add(zt)}_panUp(e,t){this.screenSpacePanning===!0?zt.setFromMatrixColumn(t,1):(zt.setFromMatrixColumn(t,0),zt.crossVectors(this.object.up,zt)),zt.multiplyScalar(e),this._panOffset.add(zt)}_pan(e,t){let i=this.domElement;if(this.object.isPerspectiveCamera){let r=this.object.position;zt.copy(r).sub(this.target);let s=zt.length();s*=Math.tan(this.object.fov/2*Math.PI/180),this._panLeft(2*e*s/i.clientHeight,this.object.matrix),this._panUp(2*t*s/i.clientHeight,this.object.matrix)}else this.object.isOrthographicCamera?(this._panLeft(e*(this.object.right-this.object.left)/this.object.zoom/i.clientWidth,this.object.matrix),this._panUp(t*(this.object.top-this.object.bottom)/this.object.zoom/i.clientHeight,this.object.matrix)):(console.warn("WARNING: OrbitControls.js encountered an unknown camera type - pan disabled."),this.enablePan=!1)}_dollyOut(e){this.object.isPerspectiveCamera||this.object.isOrthographicCamera?this._scale/=e:(console.warn("WARNING: OrbitControls.js encountered an unknown camera type - dolly/zoom disabled."),this.enableZoom=!1)}_dollyIn(e){this.object.isPerspectiveCamera||this.object.isOrthographicCamera?this._scale*=e:(console.warn("WARNING: OrbitControls.js encountered an unknown camera type - dolly/zoom disabled."),this.enableZoom=!1)}_updateZoomParameters(e,t){if(!this.zoomToCursor)return;this._performCursorZoom=!0;let i=this.domElement.getBoundingClientRect(),r=e-i.left,s=t-i.top,o=i.width,a=i.height;this._mouse.x=r/o*2-1,this._mouse.y=-(s/a)*2+1,this._dollyDirection.set(this._mouse.x,this._mouse.y,1).unproject(this.object).sub(this.object.position).normalize()}_clampDistance(e){return Math.max(this.minDistance,Math.min(this.maxDistance,e))}_handleMouseDownRotate(e){this._rotateStart.set(e.clientX,e.clientY)}_handleMouseDownDolly(e){this._updateZoomParameters(e.clientX,e.clientX),this._dollyStart.set(e.clientX,e.clientY)}_handleMouseDownPan(e){this._panStart.set(e.clientX,e.clientY)}_handleMouseMoveRotate(e){this._rotateEnd.set(e.clientX,e.clientY),this._rotateDelta.subVectors(this._rotateEnd,this._rotateStart).multiplyScalar(this.rotateSpeed);let t=this.domElement;this._rotateLeft(wn*this._rotateDelta.x/t.clientHeight),this._rotateUp(wn*this._rotateDelta.y/t.clientHeight),this._rotateStart.copy(this._rotateEnd),this.update()}_handleMouseMoveDolly(e){this._dollyEnd.set(e.clientX,e.clientY),this._dollyDelta.subVectors(this._dollyEnd,this._dollyStart),this._dollyDelta.y>0?this._dollyOut(this._getZoomScale(this._dollyDelta.y)):this._dollyDelta.y<0&&this._dollyIn(this._getZoomScale(this._dollyDelta.y)),this._dollyStart.copy(this._dollyEnd),this.update()}_handleMouseMovePan(e){this._panEnd.set(e.clientX,e.clientY),this._panDelta.subVectors(this._panEnd,this._panStart).multiplyScalar(this.panSpeed),this._pan(this._panDelta.x,this._panDelta.y),this._panStart.copy(this._panEnd),this.update()}_handleMouseWheel(e){this._updateZoomParameters(e.clientX,e.clientY),e.deltaY<0?this._dollyIn(this._getZoomScale(e.deltaY)):e.deltaY>0&&this._dollyOut(this._getZoomScale(e.deltaY)),this.update()}_handleKeyDown(e){let t=!1;switch(e.code){case this.keys.UP:e.ctrlKey||e.metaKey||e.shiftKey?this.enableRotate&&this._rotateUp(wn*this.keyRotateSpeed/this.domElement.clientHeight):this.enablePan&&this._pan(0,this.keyPanSpeed),t=!0;break;case this.keys.BOTTOM:e.ctrlKey||e.metaKey||e.shiftKey?this.enableRotate&&this._rotateUp(-wn*this.keyRotateSpeed/this.domElement.clientHeight):this.enablePan&&this._pan(0,-this.keyPanSpeed),t=!0;break;case this.keys.LEFT:e.ctrlKey||e.metaKey||e.shiftKey?this.enableRotate&&this._rotateLeft(wn*this.keyRotateSpeed/this.domElement.clientHeight):this.enablePan&&this._pan(this.keyPanSpeed,0),t=!0;break;case this.keys.RIGHT:e.ctrlKey||e.metaKey||e.shiftKey?this.enableRotate&&this._rotateLeft(-wn*this.keyRotateSpeed/this.domElement.clientHeight):this.enablePan&&this._pan(-this.keyPanSpeed,0),t=!0;break}t&&(e.preventDefault(),this.update())}_handleTouchStartRotate(e){if(this._pointers.length===1)this._rotateStart.set(e.pageX,e.pageY);else{let t=this._getSecondPointerPosition(e),i=.5*(e.pageX+t.x),r=.5*(e.pageY+t.y);this._rotateStart.set(i,r)}}_handleTouchStartPan(e){if(this._pointers.length===1)this._panStart.set(e.pageX,e.pageY);else{let t=this._getSecondPointerPosition(e),i=.5*(e.pageX+t.x),r=.5*(e.pageY+t.y);this._panStart.set(i,r)}}_handleTouchStartDolly(e){let t=this._getSecondPointerPosition(e),i=e.pageX-t.x,r=e.pageY-t.y,s=Math.sqrt(i*i+r*r);this._dollyStart.set(0,s)}_handleTouchStartDollyPan(e){this.enableZoom&&this._handleTouchStartDolly(e),this.enablePan&&this._handleTouchStartPan(e)}_handleTouchStartDollyRotate(e){this.enableZoom&&this._handleTouchStartDolly(e),this.enableRotate&&this._handleTouchStartRotate(e)}_handleTouchMoveRotate(e){if(this._pointers.length==1)this._rotateEnd.set(e.pageX,e.pageY);else{let i=this._getSecondPointerPosition(e),r=.5*(e.pageX+i.x),s=.5*(e.pageY+i.y);this._rotateEnd.set(r,s)}this._rotateDelta.subVectors(this._rotateEnd,this._rotateStart).multiplyScalar(this.rotateSpeed);let t=this.domElement;this._rotateLeft(wn*this._rotateDelta.x/t.clientHeight),this._rotateUp(wn*this._rotateDelta.y/t.clientHeight),this._rotateStart.copy(this._rotateEnd)}_handleTouchMovePan(e){if(this._pointers.length===1)this._panEnd.set(e.pageX,e.pageY);else{let t=this._getSecondPointerPosition(e),i=.5*(e.pageX+t.x),r=.5*(e.pageY+t.y);this._panEnd.set(i,r)}this._panDelta.subVectors(this._panEnd,this._panStart).multiplyScalar(this.panSpeed),this._pan(this._panDelta.x,this._panDelta.y),this._panStart.copy(this._panEnd)}_handleTouchMoveDolly(e){let t=this._getSecondPointerPosition(e),i=e.pageX-t.x,r=e.pageY-t.y,s=Math.sqrt(i*i+r*r);this._dollyEnd.set(0,s),this._dollyDelta.set(0,Math.pow(this._dollyEnd.y/this._dollyStart.y,this.zoomSpeed)),this._dollyOut(this._dollyDelta.y),this._dollyStart.copy(this._dollyEnd);let o=(e.pageX+t.x)*.5,a=(e.pageY+t.y)*.5;this._updateZoomParameters(o,a)}_handleTouchMoveDollyPan(e){this.enableZoom&&this._handleTouchMoveDolly(e),this.enablePan&&this._handleTouchMovePan(e)}_handleTouchMoveDollyRotate(e){this.enableZoom&&this._handleTouchMoveDolly(e),this.enableRotate&&this._handleTouchMoveRotate(e)}_addPointer(e){this._pointers.push(e.pointerId)}_removePointer(e){delete this._pointerPositions[e.pointerId];for(let t=0;t<this._pointers.length;t++)if(this._pointers[t]==e.pointerId){this._pointers.splice(t,1);return}}_isTrackingPointer(e){for(let t=0;t<this._pointers.length;t++)if(this._pointers[t]==e.pointerId)return!0;return!1}_trackPointer(e){let t=this._pointerPositions[e.pointerId];t===void 0&&(t=new Re,this._pointerPositions[e.pointerId]=t),t.set(e.pageX,e.pageY)}_getSecondPointerPosition(e){let t=e.pointerId===this._pointers[0]?this._pointers[1]:this._pointers[0];return this._pointerPositions[t]}_customWheelEvent(e){let t=e.deltaMode,i={clientX:e.clientX,clientY:e.clientY,deltaY:e.deltaY};switch(t){case 1:i.deltaY*=16;break;case 2:i.deltaY*=100;break}return e.ctrlKey&&!this._controlActive&&(i.deltaY*=10),i}};function LI(n){this.enabled!==!1&&(this._pointers.length===0&&(this.domElement.setPointerCapture(n.pointerId),this.domElement.addEventListener("pointermove",this._onPointerMove),this.domElement.addEventListener("pointerup",this._onPointerUp)),!this._isTrackingPointer(n)&&(this._addPointer(n),n.pointerType==="touch"?this._onTouchStart(n):this._onMouseDown(n)))}function UI(n){this.enabled!==!1&&(n.pointerType==="touch"?this._onTouchMove(n):this._onMouseMove(n))}function OI(n){switch(this._removePointer(n),this._pointers.length){case 0:this.domElement.releasePointerCapture(n.pointerId),this.domElement.removeEventListener("pointermove",this._onPointerMove),this.domElement.removeEventListener("pointerup",this._onPointerUp),this.dispatchEvent(vv),this.state=mt.NONE;break;case 1:let e=this._pointers[0],t=this._pointerPositions[e];this._onTouchStart({pointerId:e,pageX:t.x,pageY:t.y});break}}function FI(n){let e;switch(n.button){case 0:e=this.mouseButtons.LEFT;break;case 1:e=this.mouseButtons.MIDDLE;break;case 2:e=this.mouseButtons.RIGHT;break;default:e=-1}switch(e){case or.DOLLY:if(this.enableZoom===!1)return;this._handleMouseDownDolly(n),this.state=mt.DOLLY;break;case or.ROTATE:if(n.ctrlKey||n.metaKey||n.shiftKey){if(this.enablePan===!1)return;this._handleMouseDownPan(n),this.state=mt.PAN}else{if(this.enableRotate===!1)return;this._handleMouseDownRotate(n),this.state=mt.ROTATE}break;case or.PAN:if(n.ctrlKey||n.metaKey||n.shiftKey){if(this.enableRotate===!1)return;this._handleMouseDownRotate(n),this.state=mt.ROTATE}else{if(this.enablePan===!1)return;this._handleMouseDownPan(n),this.state=mt.PAN}break;default:this.state=mt.NONE}this.state!==mt.NONE&&this.dispatchEvent(Sp)}function kI(n){switch(this.state){case mt.ROTATE:if(this.enableRotate===!1)return;this._handleMouseMoveRotate(n);break;case mt.DOLLY:if(this.enableZoom===!1)return;this._handleMouseMoveDolly(n);break;case mt.PAN:if(this.enablePan===!1)return;this._handleMouseMovePan(n);break}}function BI(n){this.enabled===!1||this.enableZoom===!1||this.state!==mt.NONE||(n.preventDefault(),this.dispatchEvent(Sp),this._handleMouseWheel(this._customWheelEvent(n)),this.dispatchEvent(vv))}function zI(n){this.enabled!==!1&&this._handleKeyDown(n)}function VI(n){switch(this._trackPointer(n),this._pointers.length){case 1:switch(this.touches.ONE){case ar.ROTATE:if(this.enableRotate===!1)return;this._handleTouchStartRotate(n),this.state=mt.TOUCH_ROTATE;break;case ar.PAN:if(this.enablePan===!1)return;this._handleTouchStartPan(n),this.state=mt.TOUCH_PAN;break;default:this.state=mt.NONE}break;case 2:switch(this.touches.TWO){case ar.DOLLY_PAN:if(this.enableZoom===!1&&this.enablePan===!1)return;this._handleTouchStartDollyPan(n),this.state=mt.TOUCH_DOLLY_PAN;break;case ar.DOLLY_ROTATE:if(this.enableZoom===!1&&this.enableRotate===!1)return;this._handleTouchStartDollyRotate(n),this.state=mt.TOUCH_DOLLY_ROTATE;break;default:this.state=mt.NONE}break;default:this.state=mt.NONE}this.state!==mt.NONE&&this.dispatchEvent(Sp)}function $I(n){switch(this._trackPointer(n),this.state){case mt.TOUCH_ROTATE:if(this.enableRotate===!1)return;this._handleTouchMoveRotate(n),this.update();break;case mt.TOUCH_PAN:if(this.enablePan===!1)return;this._handleTouchMovePan(n),this.update();break;case mt.TOUCH_DOLLY_PAN:if(this.enableZoom===!1&&this.enablePan===!1)return;this._handleTouchMoveDollyPan(n),this.update();break;case mt.TOUCH_DOLLY_ROTATE:if(this.enableZoom===!1&&this.enableRotate===!1)return;this._handleTouchMoveDollyRotate(n),this.update();break;default:this.state=mt.NONE}}function HI(n){this.enabled!==!1&&n.preventDefault()}function GI(n){n.key==="Control"&&(this._controlActive=!0,this.domElement.getRootNode().addEventListener("keyup",this._interceptControlUp,{passive:!0,capture:!0}))}function WI(n){n.key==="Control"&&(this._controlActive=!1,this.domElement.getRootNode().removeEventListener("keyup",this._interceptControlUp,{passive:!0,capture:!0}))}var qI="hcp.viewport.review",Vu=n=>Array.isArray(n)&&n.length===3&&n.every(Number.isFinite),Ba=n=>typeof n=="string"&&/^(0|[1-9][0-9]*)$/.test(n),XI=({capture:n})=>JSON.stringify([n.study,n.session,n.generation]),jI=(n,e)=>n.localeCompare(e,void 0,{numeric:!0}),$u=n=>n.slice(n.indexOf("/")+1),Tn=(n,e)=>{if(!n)throw new Error(e)};function YI(n){let{catalogue_selection:e,catalogue_revision:t}=n.source;return{study:n.capture.study,selection:e,revision:t}}function Va(n){let e=n.frame.focal_fields.map(t=>JSON.stringify([t.kind,t.value,t.level_node,t.use])).sort();return JSON.stringify([n.capture.study,e])}var ZI=(n,e)=>n?.study===e.study&&typeof e.selection=="string"&&typeof e.revision=="string"&&n.selection===e.selection&&n.revision===e.revision;function xv(n,e){let t=av(n.observation??n),i=n.observation!==void 0;i&&Tn((n.status===void 0||n.status==="ok")&&String(n.completed_tick)===t.capture.tick&&String(n.generation)===t.execution?.prepared_generation,"Native inspection and snapshot generation or tick disagree.");let r=new Map(t.particles.map(h=>[h.id,h])),s=new Map,o=e?.occurrences??n.inspection?.occurrences??n.source_occurrences??[];Tn(Array.isArray(o),"Invalid occurrence inventory.");for(let h of o){Tn(typeof h.id=="string"&&h.id.startsWith(t.capture.study+"/")&&typeof h.definition=="string"&&typeof h.revision=="string"&&Ba(h.exact_mass)&&Number.isInteger(h.level_node)&&t.bindings[h.level_node]&&(!h.parent||typeof h.parent.id=="string"&&Number.isInteger(h.parent.ordinal)&&h.parent.ordinal>=0&&Ba(h.parent.exact_share))&&(!h.organizer||typeof h.organizer=="string")&&(h.pinned===void 0||h.pinned===!0)&&!s.has(h.id),"Invalid or duplicate declared occurrence.");let y=r.get(h.id);Tn(!y||y.definition===h.definition,"Occurrence inventory definition differs from captured position."),s.set(h.id,{...h,label:y?.label||h.label||"",level:t.bindings[h.level_node].level,exposed:!!y})}for(let h of r.values())s.has(h.id)||s.set(h.id,{...h,exposed:!0});if(e&&n.source_occurrences)for(let h of n.source_occurrences){let y=s.get(h.id);Tn(y?.revision===h.revision&&y?.definition===h.definition,"Declared occurrence differs from the capture revision.")}let a=new Map,c=new Map;function l(h,y,x){h.has(y)||h.set(y,new Set),h.get(y).add(x)}let u=new Map;for(let h of s.values()){(!u.has(h.definition)||!u.get(h.definition).label&&h.label)&&u.set(h.definition,h);let y=h.parent?.id;y&&s.has(y)&&y!==h.id&&(l(a,y,h.id),l(c,y,h.id)),h.organizer&&s.has(h.organizer)&&h.organizer!==h.id&&l(a,h.organizer,h.id)}let d=new Map,f=new Map,p=new Map,_=new Map(t.execution?.comparisons.map(h=>[h.comparison,h.field.record]));for(let h of n.live_fields??[]){Tn(Ba(h.comparison)&&Number.isInteger(h.record)&&!d.has(h.comparison)&&!f.has(h.record)&&(!_.size||_.get(h.comparison)===h.record)&&typeof h.object=="string"&&(h.position===void 0||Vu(h.position))&&(h.mass===void 0||Number.isFinite(h.mass)&&h.mass>=0)&&(!h.organizer||r.has(h.organizer)),"Invalid or mismatched native field record.");let y=u.get(h.object),x=s.get(h.organizer),v={...h,label:x?.label||y?.label||$u(h.object),definitionLevel:y?.level,level:t.bindings[h.level_node]?.level,members:new Map};d.set(v.comparison,v),f.set(h.record,v)}for(let h of n.participation??[]){let y=f.get(h.field_record);Tn(y&&r.has(h.occurrence)&&Ba(h.exact_count)&&Number.isInteger(h.ordinal)&&h.ordinal>=0&&Number.isFinite(h.share)&&h.share>=0&&h.share<=1,"Invalid native participation row."),y.members.has(h.occurrence)||y.members.set(h.occurrence,[]);let x=y.members.get(h.occurrence);Tn(!x.some(v=>v.ordinal===h.ordinal),"Duplicate native participation ordinal."),x.push({ordinal:h.ordinal,exact:h.exact_count,fraction:h.share}),l(p,h.occurrence,y.comparison),y.organizer&&y.organizer!==h.occurrence&&l(a,y.organizer,h.occurrence)}let g=new Map;for(let h of n.inspection?.connectors??[])Tn(r.has(h.id)&&r.has(h.parent)&&h.id!==h.parent&&!g.has(h.id)&&Vu(h.offset),"Invalid or mismatched connector coordinate."),g.set(h.id,h);for(let h of g.keys()){let y=new Set;for(let x=h;g.has(x);x=g.get(x).parent)Tn(!y.has(x),"Connector path contains a cycle."),y.add(x)}let m=!!e||!!n.inspection?.occurrences;return{snapshot:t,particles:r,occurrences:s,fields:d,byOccurrence:p,children:a,components:c,connectors:g,fullInventory:m,enriched:i,participationAvailable:Array.isArray(n.participation),coefficient:t.source.parameters?.centroid_streams?t.source.parameters.centroid_stream_strength:void 0}}function Mp(n){let e=JSON.parse(n);if(Tn(e&&typeof e=="object"&&!Array.isArray(e),"Unsupported capture."),e.schema!==qI)return{captures:[xv(e,null)],tickOffset:0n,review:!1};let{captures:t,inventory:i,tick_offset:r}=e;Tn(e.version===1&&Ba(r)&&Array.isArray(t)&&t.length,"Unsupported review bundle.");let s=t.map(c=>(Tn(c.observation&&(!i||ZI(i.provenance,YI(c.observation))),"Review inventory belongs to a different study or catalogue revision."),xv(c,i))),o=s[0].snapshot.capture,a=-1n;for(let{snapshot:{capture:c}}of s){let l=BigInt(c.tick);Tn(c.study===o.study&&c.session===o.session&&l>a,"Review poses must be ordered completed ticks from one study session."),a=l}return{captures:s,tickOffset:BigInt(r),review:!0}}function bv(n,e){let t=()=>({hit:!1,ids:new Set,children:new Map}),i=t(),r=n.particles;function s(a,c){let l=i;l.ids.add(c);for(let u of a)l.children.has(u)||l.children.set(u,t()),l=l.children.get(u),l.ids.add(c);l.hit=!0}function o(a,c,l,u){let d=r.has(a)?[a,...l]:l;u.add(a);let f=new Set([n.occurrences.get(a)?.organizer]);for(let _ of n.byOccurrence.get(a)??[])f.add(n.fields.get(_)?.organizer);let p=[...f].filter(_=>n.occurrences.has(_)&&!u.has(_));if(p.length)for(let _ of p)o(_,c,d,u);else s(d,c);u.delete(a)}for(let a of new Set(e))r.has(a)&&o(a,a,[],new Set);return i}function Sv(n,e){let t=new Map,i=new Map,r=new Map,s=(a,c,l,u)=>{a.has(c)||a.set(c,{...u,selected:new Set}),a.get(c).selected.add(l)};for(let a of e){let c=new Set,l=(p,_)=>{if(c.has(p))return;c.add(p);let g=n.occurrences.get(p);if(g){for(let m of n.byOccurrence.get(p)??[]){let h=n.fields.get(m);_||s(i,m,a,{field:h}),((h.level??g.level)>g.level||h.organizer&&h.organizer!==p)&&s(t,"field:"+m,a,{field:h}),h.organizer&&h.organizer!==p&&l(h.organizer,_+1)}for(let m of[g.organizer,g.parent?.id]){let h=n.occurrences.get(m);!h||m===p||(s(t,"occurrence:"+m,a,{object:h}),l(m,_+1))}}};l(a,0);let u=new Set,d=[];for(let p=n.occurrences.get(a);p&&!u.has(p.id);p=n.occurrences.get(p.parent?.id))d.push(p),u.add(p.id);let f=JSON.stringify([...d].reverse().map(p=>p.definition));r.has(f)||r.set(f,[]),r.get(f).push(d.reverse())}let o=a=>a.field?.level??a.object?.level??-1;return{meta:[...t.values()].sort((a,c)=>o(c)-o(a)),fields:[...i.values()].sort((a,c)=>jI(a.field.comparison,c.field.comparison)),objects:[...r.values()]}}var yr=({kind:n,id:e,object:t,organizer:i})=>JSON.stringify([n,e,t,i]),za=class{tracks=new Map;timeline=null;tick=null;reference=null;segment=0;length=32n;update(e,t,i,r=0n){let s=BigInt(e.snapshot.capture.tick)+r,o=XI(e.snapshot);(o!==this.timeline||s<this.tick)&&++this.segment,this.timeline=o,this.tick=s,this.reference=e.snapshot.frame.reference,i>0n&&(this.length=i);let a=new Set(t.map(yr));for(let c of this.tracks.keys())a.has(c)||this.tracks.delete(c);for(let c of t){let l=yr(c);this.tracks.has(l)||this.tracks.set(l,[]);let u=this.tracks.get(l),d=s-this.length,f=u.filter(m=>m.tick>=d&&m.tick<=s),p=c.kind==="occurrence",_=p?e.particles.get(c.id)?.position:c.available===!1?null:e.fields.get(c.id)?.position,g=p?e.connectors.get(c.id):null;if((_||g)&&!f.some(m=>m.segment===this.segment&&m.tick===s)){let m=f.findIndex(h=>h.timeline===o&&h.tick===s);m>=0&&f.splice(m,1),f.push({tick:s,timeline:o,segment:this.segment,position:_,connector:g,reference:e.snapshot.frame.reference})}this.tracks.set(l,f)}}observations(e){return this.tracks.get(yr(e))??[]}tail(e,t=null){let i=this.observations(e).map(p=>{let _=t?e.id===t&&e.kind==="occurrence"&&p.position?[0,0,0]:p.connector?.parent===t?p.connector.offset:null:p.position;return{...p,position:_}}).filter(p=>p.position),r=i.at(-1);if(!r)return null;let s=t?[0,0,0]:ao(this.reference,r.reference),o=r.position.map((p,_)=>p+s[_]),a=i.slice(0,-1).map(p=>{let _=t?[0,0,0]:ao(r.reference,p.reference);return{tick:p.tick,segment:p.segment,relative:r.position.map((g,m)=>p.position[m]-g+_[m])}}).filter(p=>Vu(p.relative)),c={current:o,tick:r.tick,segment:r.segment,recorded:a,estimate:null},l=a.findLast(p=>p.segment===r.segment);if(!l||r.tick!==this.tick||r.segment!==this.segment)return c;let u=r.tick-l.tick,d=l.relative.map(p=>-p/Number(u)),f=l.relative.map(p=>p*(Number(this.length)/Number(u)));return Vu(f)&&(c.estimate={extension:f,velocity:d,elapsed:u,previousTick:l.tick}),c}};function Mv(n,e,t){if(!n?.position||!(n.mass>0)||!Number.isFinite(e)||!(e>0)||!Number.isFinite(t)||!(t>0))return null;let i=Math.sqrt(e)*(Math.sqrt(n.mass)/Math.sqrt(t));return Number.isFinite(i)&&i>0?i:null}function Ev(n,e){let t=Math.max(n.radius,e.radius),i=e.position.map((u,d)=>u-n.position[d]),r=Math.hypot(...i),s=r/t,o=n.radius/t,a=e.radius/t;if(s>o+a)return{kind:"separate"};if(s===o+a)return{kind:"touching"};if(s<=Math.abs(o-a))return{kind:"contained",sphere:o<a?0:1};let c=(s*s+(o-a)*(o+a))/(2*s),l=u=>Math.acos(Math.max(-1,Math.min(1,u)));return{kind:"lens",direction:i.map(u=>u/r),angles:[l(c/o),l((s-c)/a)]}}var et=n=>document.getElementById(n);function Oe(n,e,t){let i=document.createElement(n);return e&&(i.textContent=e),t&&(i.className=t),i}function on(n,e){let t=Oe("button",n);return t.type="button",t.addEventListener("click",e),t}function pn(n){return`${n.label||"Unlabelled"} \xB7 #${$u(n.id)}`}function lo(n,e){let t=[...e.members.keys()].map(r=>n.occurrences.get(r)?.label).find(r=>r&&new RegExp("^\\p{L}$","u").test(r));return`${e.definitionLevel===2&&t?`Glyph ${t}`:e.label} \xB7 field ${e.comparison}`}function Tv(n,e){let t=on("Track trail",()=>e.toggleTrail(n));return t.dataset.trailKey=yr(n),t.setAttribute("aria-label",`Track trail for ${n.label}`),t.setAttribute("aria-pressed",String(e.tracking(t.dataset.trailKey))),t}function Av(n,e,t){return Tv({kind:"field",id:e.comparison,object:e.object,organizer:e.organizer,label:lo(n,e)},t)}function co(n,e){let t=Oe("div",null,"review-entry");if(t.dataset.occurrence=n.id,t.append(n.exposed?on(pn(n),()=>e.inspectOccurrence(n.id)):pn(n)),t.append(Oe("small",`LoD ${n.level} \xB7 ${n.pinned?"Pinned organizer \xB7 ":""}${n.exposed?"Exposed":"Folded"}`)),n.parent&&t.append(Oe("small",`Component ${n.parent.ordinal} \xB7 exact share ${n.parent.exact_share}`)),n.exposed){let i=Oe("div",null,"row");i.append(on("Go to space",()=>e.goTo({kind:"occurrence",id:n.id}))),t.append(i)}return t}function Hu(n,e){let t=Oe("details");return t.append(Oe("summary",n)),t.addEventListener("toggle",()=>{t.open&&t.childElementCount===1&&t.append(e())}),t}function Rv(n,e,t,i=new Set([e])){let r=Oe("div",null,"children"),s=[...n.children.get(e)??[]].filter(o=>!i.has(o));if(!s.length)return Oe("p",n.fullInventory?"No further contents in the study.":"Further contents unavailable in this capture.","muted");for(let o of s){let a=co(n.occurrences.get(o),t),c=new Set([...i,o]);[...n.children.get(o)??[]].some(l=>!c.has(l))&&a.append(Hu("Inspect contents",()=>Rv(n,o,t,c))),r.append(a)}return r}function Cv(n,e,t,i=new Set([e])){let r=Oe("div",null,"children");for(let s of n.components.get(e)??[]){if(i.has(s))continue;let o=n.occurrences.get(s),a=co(o,t);a.append(Oe("small",o.definition)),n.components.has(s)&&a.append(Hu("Internal definitions",()=>Cv(n,s,t,new Set([...i,s])))),r.append(a)}return r}function wv(n,e,t,i){let r=Oe("div",null,"review-entry");r.dataset.fieldEntry=e.comparison;let s=on(lo(n,e),()=>i.toggleField(e.comparison));s.dataset.field=e.comparison,s.setAttribute("aria-pressed",String(i.highlighted(e.comparison))),r.append(s),t&&r.append(Oe("small",t));let o=n.occurrences.get(e.organizer);r.append(Oe("small",o?`Organizer ${pn(o)}`:"No dedicated organizer reported"));let a=Oe("div",null,"row");return a.append(Av(n,e,i)),e.position?a.append(on("Go to centre",()=>i.goTo({kind:"field",id:e.comparison}))):r.append(Oe("small","Centre unavailable")),r.append(a),r}function Pv(n,e,t,i,r){let s=n.occurrences.get(t)??e.get(t),o=(i==="stack"?[...e.keys()]:[t]).filter(f=>n.occurrences.has(f));et("selection-count").textContent=`Selection stack \xB7 ${e.size}`,et("inspection-name").textContent=s?`Inspecting ${pn(s)}`:"",et("inspection-name").hidden=!s;let a=et("inspection-actions");if(a.replaceChildren(),a.hidden=!s,s){let f=n.particles.has(t),p=on(e.has(t)?"In stack":"Add to stack",()=>r.addToStack([t]));p.id="add-to-stack",p.disabled=e.has(t)||!f;let _=Tv({kind:"occurrence",id:t,label:pn(s)},r);_.id="track-occurrence",_.dataset.targetId=t,_.disabled=!f&&!r.tracking(_.dataset.trailKey),a.append(p,_)}et("selection-review").hidden=!o.length&&!e.size,et("inspection-scope-label").hidden=!e.size,et("inspection-scope").value=i;for(let f of["selected-set","available-fields","meta-stack","object-stack","contents"])et(f).replaceChildren();for(let[f,p]of e){let _=Oe("div",null,"review-entry");_.dataset.stackMember=f;let g=on(pn(p),()=>r.inspectOccurrence(f));g.title=f,g.setAttribute("aria-pressed",String(f===t));let m=on(`Remove ${pn(p)}`,()=>r.removeFromStack(f));n.particles.has(f)||_.append(Oe("small","Pose unavailable at this tick")),_.append(g,m),et("selected-set").append(_)}if(!o.length){e.size&&et("available-fields").append(Oe("p",i==="stack"?"Stack details unavailable at this tick.":"Choose an occurrence to inspect.","muted"));return}let{meta:c,fields:l,objects:u}=Sv(n,o),d=f=>i!=="stack"||e.size<2?"":f.size===e.size?`Shared by all ${e.size}`:`For ${[...f].map(p=>"#"+$u(p)).join(", ")}`;for(let f of o){let p=n.occurrences.get(f),_=co(p,r);_.append(Rv(n,f,r)),et("contents").append(_)}for(let f of u){let p=Oe("div",null,"review-entry");p.append(Oe("small",f.length>1?`Shared definition path \xB7 ${f.length} occurrences`:"Definition path"));for(let _ of f){let g=Oe("div",null,"children");for(let m of _){let h=co(m,r);h.append(Oe("small",m.definition));let y=[...n.components.get(m.parent?.id)??[]].filter(x=>x!==m.id);y.length&&h.append(Hu(`${y.length} siblings at LoD ${m.level}`,()=>{let x=Oe("div",null,"children");for(let v of y)x.append(co(n.occurrences.get(v),r));return x})),m===_.at(-1)&&n.components.has(m.id)&&h.append(Hu("Internal definitions",()=>Cv(n,m.id,r))),g.append(h)}p.append(g)}et("object-stack").append(p)}for(let f of c){let p=d(f.selected),_=f.field?wv(n,f.field,p,r):co(f.object,r);!f.field&&p&&_.append(Oe("small",p)),et("meta-stack").append(_)}c.length||et("meta-stack").append(Oe("p","No coarser organizer in this capture.","muted")),l.sort((f,p)=>+(p.field.definitionLevel===2)-+(f.field.definitionLevel===2));for(let{field:f,selected:p}of l)et("available-fields").append(wv(n,f,d(p),r));l.length||et("available-fields").append(Oe("p",n.participationAvailable?"No field membership reported.":"Membership unavailable in this capture.","muted"))}function Iv(n,e,t,i,r,s,o){let a=[],c=e;for(let m of t){if(!c.children.has(m))break;a.push(m),c=c.children.get(m)}let l=e.ids.size,u=c.ids.size,d=a.map(m=>pn(n.occurrences.get(m)));et("hit-picker").hidden=!l,et("hit-count").textContent=a.length?`${u.toLocaleString()} of ${l.toLocaleString()} hits`:`${l.toLocaleString()} ${l===1?"mark":"stacked marks"} under pointer`,et("hit-path").hidden=!a.length,et("hit-path").textContent=d.join(" / ");let f=et("hit-choices"),p=JSON.stringify(a),_=f.dataset.path===p?f.scrollTop:0;f.dataset.path=p,f.replaceChildren(),a.length&&f.append(on("Up one organizer",()=>o(a.slice(0,-1)))),u>1&&f.append(on(`Add ${u.toLocaleString()} hits to stack`,()=>s.addToStack([...c.ids])));function g(m){let h=on(pn(n.occurrences.get(m)),()=>s.inspectOccurrence(m));h.dataset.hit=m,h.setAttribute("aria-pressed",String(m===i)),r.has(m)&&h.append(Oe("small","In stack")),f.append(h)}c.hit&&g(a.at(-1));for(let[m,h]of c.children){if(!h.children.size){g(m);continue}let y=n.occurrences.get(m),x=on(pn(y),()=>o([...a,m]));x.dataset.hitBranch=m,x.append(Oe("small",`${h.ids.size.toLocaleString()} ${h.ids.size===1?"hit":"hits"} \xB7 LoD ${y.level}`)),f.append(x)}return f.scrollTop=_,a}function KI(n){return n.map(e=>e.toPrecision(7)).join(", ")}function Dv(n,e,t){let{fields:i,unavailableFields:r,overlaps:s,threshold:o,tails:a,local:c}=e,l=n.coefficient;et("stream-law").textContent=l>0?`Individual inverse-square stream \xB7 r = \u221A(kM/T) \xB7 k = ${l}`:"Stream coefficient unavailable in this capture.",et("threshold").disabled=!(l>0),et("threshold").setAttribute("aria-invalid",String(!(o>0)||!Number.isFinite(o))),et("frame-auras").disabled=!i.some(u=>u.radius!==null),et("overlaps").textContent=s.length?s.map(({ids:u,kind:d})=>`${u.join(" & ")} \xB7 ${{lens:"3D overlap",contained:"3D overlap (contained)",touching:"Touching",separate:"Separate in 3D"}[d]}`).join(" \xB7 "):"",c&&i.length&&(et("overlaps").textContent="Use Frame auras to compare field centres in study space.");for(let u of et("review").querySelectorAll("[data-field]"))u.setAttribute("aria-pressed",String(t.highlighted(u.dataset.field)));for(let u of et("review").querySelectorAll("[data-trail-key]")){let d=t.tracking(u.dataset.trailKey);u.setAttribute("aria-pressed",String(d)),u.id==="track-occurrence"&&(u.disabled=!n.particles.has(u.dataset.targetId)&&!d)}et("active-fields").replaceChildren(),!i.length&&!r.length&&et("active-fields").append(Oe("p","Choose a membership field to highlight its participants.","muted"));for(let{id:u,colour:d,label:f}of r){let p=Oe("div",f,"review-entry");p.style.setProperty("--entry-accent",d),p.append(Oe("small","Field unavailable at this tick"),on("Remove highlight",()=>t.toggleField(u))),et("active-fields").append(p)}for(let{field:u,colour:d,radius:f,representable:p}of i){let _=Oe("div",null,"review-entry");_.dataset.activeField=u.comparison,_.style.setProperty("--entry-accent",d),_.append(Oe("strong",lo(n,u)));let g=Oe("div",null,"row");u.position&&g.append(on("Go to centre",()=>t.goTo({kind:"field",id:u.comparison}))),g.append(Av(n,u,t),on("Remove highlight",()=>t.toggleField(u.comparison))),_.append(g),_.append(Oe("small",`Source mass ${u.mass??"unavailable"} \xB7 ${u.members.size} participants`)),u.position&&_.append(Oe("small",`\u25C6 Inclusive barycentre ${KI(u.position)}`)),_.append(Oe("small",f===null?"Aura radius unavailable":`Aura radius ${f.toExponential(5)} base units${p||c?"":" \xB7 use Frame auras"}`));let m=Oe("ol",null,"review-members");for(let[h,y]of u.members){let x=i.filter(w=>w.field.members.has(h)).length,v=Oe("li",pn(n.occurrences.get(h)));v.title=h,v.dataset.member=h,v.append(Oe("small",y.map(w=>`Ordinal ${w.ordinal} \xB7 exact share ${w.exact} \xB7 fraction ${w.fraction}`).join(" / "))),x>1&&v.append(Oe("small",`Shared across ${x} highlights`)),m.append(v)}u.members.size&&_.append(m),et("active-fields").append(_)}et("tail-status").replaceChildren(),a.length||et("tail-status").append(Oe("p","Use Track trail on an occurrence or field.","muted"));for(let u of a){let{kind:d,id:f,label:p,result:_}=u,g=Oe("div",null,"review-entry");g.dataset.trail=f,g.dataset.trailKind=d;let m="Pose unavailable in this frame";if(_){let{tick:y,recorded:x,estimate:v}=_;m=x.length?`${x.length+1} recorded poses`:`Start at tick ${y}`,v&&(m+=` \xB7 Estimate from tick ${v.previousTick} \xB7 ${v.elapsed} ticks between samples`)}let h=on("Stop trail",()=>t.stopTrail(yr(u)));h.setAttribute("aria-label",`Stop trail for ${p}`),g.append(Oe("strong",p),Oe("small",m),h),et("tail-status").append(g)}}var vr=n=>n?.every(e=>Number.isFinite(Math.fround(e))),Nv=(n,e)=>n.map((t,i)=>t+e[i]),$a=n=>new D().fromArray(n),JI=new D(0,1,0),Gu=class{constructor(e){this.layer=new Pi,e.add(this.layer),this.markers=[]}resize(e){for(let t of this.markers)t.scale.setScalar(Math.max(e.near*.02,e.position.distanceTo(t.position)*.009))}update({fields:e,overlaps:t,tails:i,pinned:r,selected:s,place:o,units:a}){for(let u of[...this.layer.children])u.isSprite||u.geometry.dispose(),u.material.dispose(),u.removeFromParent();this.markers.length=0;let c=(u,d,f)=>{let p=new qt(f,new zn({color:d,depthTest:!1}));p.position.fromArray(u),p.renderOrder=6,this.markers.push(p),this.layer.add(p)},l=(u,d,f,p=Math.PI,_=null)=>{let g=new qt(new jo(1,40,24,0,Math.PI*2,0,p),f);g.position.fromArray(u),g.scale.setScalar(d),_&&g.quaternion.setFromUnitVectors(JI,$a(_)),this.layer.add(g)};for(let u of r)c(u,"#e4c58b",new ir(1,1,1));for(let{point:u,radius:d}of s){let f=new Bo(new Us({color:"#e8f6f5",opacity:.23,transparent:!0,depthWrite:!1,depthTest:!1}));f.position.fromArray(u),f.scale.setScalar(d*2.6),this.layer.add(f)}for(let u of e)vr(u.point)&&c(u.point,u.colour,new Xo(1)),u.representable&&(l(u.point,u.scaledRadius,new zn({color:u.colour,transparent:!0,opacity:.1,depthWrite:!1,side:Ln})),l(u.point,u.scaledRadius,new zn({color:u.colour,transparent:!0,opacity:.13,depthWrite:!1,wireframe:!0})));for(let{pair:u,kind:d,sphere:f,angles:p,direction:_}of t){let g=()=>new zn({color:"#f4e8ff",transparent:!0,opacity:.36,depthWrite:!1,side:Ln});d==="contained"?l(u[f].point,u[f].scaledRadius,g()):d==="lens"&&u.forEach((m,h)=>l(m.point,m.scaledRadius,g(),p[h],h?_.map(y=>-y):_))}for(let{result:u}of i){if(!u)continue;let d=o(u.current);if(!vr(d))continue;if(u.estimate){let m=u.estimate.extension.map(x=>x/a),h=Nv(d,m),y=Math.hypot(...m);if(vr(h)&&Number.isFinite(y)&&y>0){let x=new Ft().setFromPoints([$a(d),$a(h)]),v=new Or(x,new Yo({color:"#ffd279",dashSize:y/15,gapSize:y/30,depthTest:!1,depthWrite:!1}));v.computeLineDistances(),v.renderOrder=7,this.layer.add(v)}}let f=new Map;for(let m of[...u.recorded,{relative:[0,0,0],segment:u.segment}]){let h=Nv(d,m.relative.map(y=>y/a));vr(h)&&(f.has(m.segment)||f.set(m.segment,[]),f.get(m.segment).push(h))}let p=[...f.values()].flat(),_=new Ft().setFromPoints(p.map($a)),g=new Go(_,new Os({color:"#bee7f4",size:6,sizeAttenuation:!1,depthTest:!1,depthWrite:!1}));g.renderOrder=8;for(let m of f.values())m.length<2||this.layer.add(new Or(new Ft().setFromPoints(m.map($a)),new Ui({color:"#bee7f4",depthWrite:!1})));this.layer.add(g)}}};var K=n=>document.getElementById(n),Wu=K("space"),Ga=new Fo,Et=new Gt(45,1,.001,1e4),Xn=new Gt,Pp=new Gu(Ga);Et.position.set(5,4,7);var Dt,Ht,Pe=null,os,An,mn=[],Gi=null,$i=[],be=null,Xi=null,Wa=0,Hi=null,Si=null,ji="occurrence",Rn=new Map,bi=new Map,ss=new Map,qa=[],qu=new za,Ep=["#7be0fc","#ffb77b","#cbb4fe","#a9edac","#fcaecf","#f3e299"],br=[],Ov,Sr=[],Ha=new Map,Zu=0,Ip=0,Dp=0,wp=!1,Tp=0,Xu=null,as=null,Ap=0,QI=110,eD=new Fr(2,2);function Fv(n){return n.onBeforeCompile=e=>{e.vertexShader=e.vertexShader.replace("#include <project_vertex>",`
      #ifdef USE_INSTANCING
        vec4 mvPosition = modelViewMatrix * instanceMatrix[3];
        float radius = instanceMatrix[0].x;
      #else
        vec4 mvPosition = modelViewMatrix[3];
        float radius = length(modelViewMatrix[0].xyz);
      #endif
      mvPosition.xy += position.xy * radius;
      gl_Position = projectionMatrix * mvPosition;
    `)},n}var tD=Fv(new zn({color:16777215})),nD=new Ft().setAttribute("position",new Ot([-1,-1,0,1,-1,0,1,1,0,-1,1,0],3)),oi=new Ho(nD,Fv(new Ui({color:16777215,transparent:!0,opacity:.35,depthWrite:!1}))),uo=new dt;oi.visible=!1;Ga.add(oi);function Wi(n=""){K("error").textContent=n,K("error").hidden=!n}function Xa(n,e,t){let i=document.createElement("dt"),r=document.createElement("dd");i.textContent=e,r.textContent=t,n.append(i,r)}function kv(){K("metrics").replaceChildren();for(let[n,e]of[["Parse + validate",Zu],["Build display",Ip],["Last render submission",Dp]])Xa(K("metrics"),n,`${e.toFixed(2)} ms`)}function wr(){!Dt||wp||(wp=!0,requestAnimationFrame(()=>{wp=!1;let n=performance.now();Xn.copy(Et,!1),as!==null&&Xn.position.sub(Ht.target).multiplyScalar(as).add(Ht.target),Pp.resize(Xn),Dt.render(Ga,Xn),Dp=performance.now()-n,kv()}))}function Np(){clearTimeout(Ap),as=null}function iD(n){let e=Xu;if(Xu=null,!n.defaultPrevented||!n.deltaY||!(e>0))return;let t=Et.position.distanceTo(Ht.target);if(!(t>0)||t===e)return;let i=as!==null&&Xn.position.distanceTo(Ht.target)||e;as=Math.sqrt(i/t),clearTimeout(Ap),Ap=setTimeout(()=>{as=null,wr()},QI),wr()}function Lv(){if(!Dt)return;let n=Wu.clientWidth,e=Wu.clientHeight;Dt.setSize(n,e),Et.aspect=n/Math.max(1,e),Et.updateProjectionMatrix(),wr()}var Mr=[0,0,0],cs=[0,0,0],ai=1,fo=[0,0,0],an=null,qi="Study space",Bv=()=>cs.some(n=>n!==0),xr=n=>n.map((e,t)=>(an?e:e-fo[t]+cs[t])/ai),Lp=n=>n>0&&Number.isFinite(n)?2**Math.floor(Math.log2(n)):1;function ja(n){if(!an)return be?.enriched&&n.id!==n.aggregate&&be.particles.has(n.aggregate)?null:n.position;if(an===n.id)return[0,0,0];let e=be.connectors.get(n.id);return e?.parent===an?e.offset:null}var zv=.001,Up=n=>n.radius>0?n.radius/ai:zv;function Vv(n,e=null){Np();let t=Fu(n),i=e??(n.length===1?n[0].position:t.centre),r=.001;for(let a of n)r=Math.max(r,Math.hypot(...a.position.map((c,l)=>c-i[l]))+(a.radius??0));let s=r*1.8/Math.sin(sa.degToRad(Et.fov/2))/Math.min(1,Et.aspect),o=Et.position.clone().sub(Ht.target).normalize();o.lengthSq()||o.set(1,.7,1).normalize(),Ht.target.fromArray(i),Et.position.copy(Ht.target).addScaledVector(o,s),Et.near=Math.max(s/1e5,1e-7),Et.far=Math.max(s*1e3,r*1e3),Et.updateProjectionMatrix(),Ht.update(),wr()}function Er(n,e=null){let t=n.map(i=>{let r=ja(i);return r&&{position:xr(r),radius:Up(i)}}).filter(i=>i&&vr(i.position));Vv(t,e)}function ju(n){if(Gi=n,K("inspection").hidden=!n||be?.enriched,K("frame-selection").disabled=!n&&![...Rn.keys()].some(e=>be?.particles.has(e)),K("details").replaceChildren(),n){let e=Pe.bindings[n.binding];for(let[i,r]of Object.entries({Label:n.label||"Not supplied",Occurrence:n.id,Definition:n.definition,"Local position":n.position.join(", "),Radius:n.radius??"Unavailable","Numerical mass":n.mass??"Unavailable","Exact structural mass":n.exact_mass,"Conceptual LoD":n.level,Binding:`${n.binding} \xB7 ${e.role} \xB7 ${e.units} units`,Exposure:n.exposure,"Aggregate context":n.aggregate}))Xa(K("details"),i,r);for(let[i,r]of Object.entries(cv(Pe,n)))Xa(K("details"),i,r);let t=mn.indexOf(n);oi.visible=t>=0,oi.visible&&(An.getMatrixAt(t,uo),oi.position.setFromMatrixPosition(uo),oi.scale.setScalar(uo.elements[0]),oi.material.color.set(be?.enriched&&!Rn.has(n.id)?"#b9a9eb":"#ffffff"))}else oi.visible=!1;for(let e of K("objects").children)e.setAttribute("aria-pressed",String(e.dataset.id===(be?.enriched?Si:n?.id))),e.dataset.stacked=String(Rn.has(e.dataset.id));wr()}var ho=()=>K("colour-mode").value==="participants",Rp=n=>(ho()?Ha.get(n.level)?.get(n.id):null)??Ou(n.mass,os.get(n.level));function Op(){K("legends").replaceChildren();let n=ho();if(K("colour-legend-title").textContent=n?"Participant spread":"Relative mass",K("colour-legend-note").textContent=n?"Evenly spaced within each exposed level. Filtering preserves the colours.":"Linear within each captured level. Ranges stay fixed while filtering.",n){for(let[e,t]of[...Ha].sort(([i],[r])=>i-r)){let i=document.createElement("div");i.className="legend";let r=document.createElement("strong");r.textContent=`LoD ${e} \xB7 ${t.size.toLocaleString()} exposed`;let s=document.createElement("div");s.className="participant-swatches",s.dataset.level=e,s.setAttribute("aria-hidden","true");for(let o of t.values()){let a=document.createElement("span");a.style.backgroundColor=o,s.append(a)}i.append(r,s),K("legends").append(i)}return}for(let[e,t]of[...os].sort(([i],[r])=>i-r)){let i=document.createElement("div");i.className="legend";let r=document.createElement("strong");r.textContent=`LoD ${e} \xB7 ${t.total} captured`;let s=document.createElement("div");s.className="spectrum",s.style.background=t.known?t.min===t.max?Ou(t.min,t):`linear-gradient(to right, ${[0,1/3,2/3,1].map(c=>Ou(t.min+c*(t.max-t.min),t)).join(",")})`:"#9ba4b4";let o=document.createElement("div");o.className="range";for(let c of[t.min,t.max]){let l=document.createElement("span");l.textContent=c??"Unavailable",o.append(l)}i.append(r,s,o);let a=document.createElement("p");a.className="muted",a.textContent=`${t.min===t.max&&t.known?"Equal mass: midpoint colour. ":""}${t.unknown} unavailable (grey).`,i.append(a),K("legends").append(i)}}function Un(n=!0){if(!Pe||!Dt)return;let e=performance.now(),t=dv(Pe,{level:K("level").value,exposure:K("exposure").value,text:K("search").value});$i=t.matched.filter(a=>ja(a));let i=new Map;for(let[a,{colour:c}]of bi)for(let l of Gv(a)?.members.keys()??[])i.set(l,i.has(l)?"#f6f8ff":c);let r=new Map(t.drawable.map(a=>[a.id,a]));for(let a of i.keys()){let c=be.particles.get(a);c&&r.set(a,c)}zv=(be.enriched?.005:Math.max(Fu(Pe.particles).radius/125,1e-4))*Number(K("point-size").value);let s=new Map;for(let a of Pe.particles){let c=ja(a);if(!c)continue;let l=xr(c),u=Up(a);vr(l)&&Number.isFinite(Math.fround(u))&&s.set(a.id,{particle:a,position:l,radius:u})}if(ho()){let a=hv([...s.values()].map(c=>c.particle),Ha);(a!==Ha||K("colour-legend-title").textContent!=="Participant spread")&&(Ha=a,Op())}if(mn=[...r.values()].filter(a=>s.has(a.id)),be.enriched&&$v(),An&&(Ga.remove(An),An.dispose(),An=null),mn.length){An=new Vo(eD,tD,mn.length);let a=new Wt,c=new Je;mn.forEach((l,u)=>{let{position:d,radius:f}=s.get(l.id);a.position.fromArray(d),a.scale.setScalar(f),a.updateMatrix(),An.setMatrixAt(u,a.matrix),An.setColorAt(u,c.set(i.get(l.id)??Rp(l)))}),An.computeBoundingSphere(),Ga.add(An)}K("counts").textContent=`${Pe.particles.length} total \xB7 ${$i.length} matched \xB7 ${mn.length} drawable`;let o=new Set($i.map(a=>a.id));if(K("omissions").textContent=be.enriched?`${mn.filter(a=>!o.has(a.id)).length} outside filters with active membership \xB7 ${mn.filter(a=>!(a.radius>0)).length} point markers`:`${Pe.particles.length-$i.length} filtered out \xB7 ${t.points} point markers`,n){K("objects").replaceChildren();for(let a of $i){let c=document.createElement("button");if(c.dataset.id=a.id,c.setAttribute("role","listitem"),ho()&&s.has(a.id)){let u=document.createElement("span");u.className="swatch",u.style.backgroundColor=Rp(a),u.setAttribute("aria-hidden","true"),c.append(u)}c.append(`${a.label||"Unlabelled"} \xB7 LoD ${a.level}`);let l=document.createElement("small");l.textContent=`${a.id} \xB7 ${a.exposure}`,c.append(l),c.addEventListener("click",()=>Fp(a.id)),K("objects").append(c)}}be.enriched&&n?Za():be.enriched?(ju(Gi),Ku(),Ya()):ju(Gi?mv($i,Gi.id):null),Ip=performance.now()-e,kv(),wr()}function Fp(n){if(!be.enriched)return ju(be.particles.get(n)??null);Si=n??null,ji="occurrence",Za()}function rD(n){for(let e of n){let t=be.occurrences.get(e);t?.exposed&&Rn.set(e,t)}Za()}function $v(){let n=new Set(mn.map(e=>e.id));Ov=bv(be,br.filter(e=>n.has(e)))}function Ku(){Sr=Iv(be,Ov,Sr,Si,Rn,kp,n=>{Sr=n,Ku(),K("hit-count").focus()})}function Hv(n,e){let t=be.fields.get(n);return t&&(!e||t.object===e.object&&t.organizer===e.organizer)?t:null}function Gv(n){return Hv(n,bi.get(n))}var kp={inspectOccurrence:Fp,addToStack:rD,removeFromStack(n){Rn.delete(n),Za()},toggleField(n){if(bi.has(n))bi.delete(n);else{let e=be.fields.get(n),{object:t,organizer:i}=e,r=new Set([...bi.values()].map(o=>o.colour)),s=Ep.find(o=>!r.has(o))??Ep[bi.size%Ep.length];bi.set(n,{colour:s,object:t,organizer:i,label:lo(be,e)})}Un(!1)},highlighted:n=>bi.has(n),tracking:n=>ss.has(n),toggleTrail(n){let e=yr(n);ss.has(e)?ss.delete(e):ss.set(e,n),Ya()},stopTrail(n){ss.delete(n),Ya()},goTo:sD};function Za(){Rn.size||(ji="occurrence"),ju(be.particles.get(Si)??null),Pv(be,Rn,Si,ji,kp),K("review-values").replaceChildren(...[...K("details").children].map(n=>n.cloneNode(!0))),Ku(),Ya()}function Ya(){if(!be?.enriched)return;let n=K("threshold").valueAsNumber,e=[],t=[];for(let[f,{colour:p,label:_}]of bi){let g=Gv(f);if(!g){t.push({id:f,colour:p,label:_});continue}let m=Mv(g,be.coefficient,n),h=!an&&g.position?xr(g.position):null,y=m===null?null:m/ai;e.push({field:g,colour:p,radius:m,point:h,scaledRadius:y,representable:vr(h)&&Math.fround(y)>0&&Number.isFinite(Math.fround(y))})}let i=[],r=e.filter(f=>f.radius!==null);for(let f=0;f<r.length;++f)for(let p=f+1;p<r.length;++p){let _=[r[f],r[p]],g=_.map(y=>y.field.comparison),[m,h]=_.map(y=>({position:y.field.position,radius:y.radius}));i.push({ids:g,pair:_,...Ev(m,h)})}let s=K("tail-enabled").checked,o=K("tail-length").value,a=/^[1-9][0-9]*$/.test(o)?BigInt(o):0n,c=[...ss.values()].map(f=>f.kind==="field"?{...f,available:!!Hv(f.id,f)}:f);qu.update(be,c,a,Xi.tickOffset);let l=c.map(f=>({...f,result:qu.tail(f,an)})),u=mn.filter(f=>Rn.has(f.id)&&f!==Gi).map(f=>({point:xr(ja(f)),radius:Up(f)})),d=mn.filter(f=>be.occurrences.get(f.id).pinned).map(f=>xr(ja(f)));Hi={fields:e,unavailableFields:t,overlaps:i,targets:c,tails:l,threshold:n,tailEnabled:s,local:an},Dv(be,Hi,kp),K("tail-length").setAttribute("aria-invalid",String(a<=0n)),K("tail-length-note").hidden=a>0n,Pp.update({fields:e,overlaps:i.filter(f=>f.pair.every(p=>p.representable)),tails:s?l:[],pinned:d,selected:u,place:xr,units:ai}),wr()}function po(){K("back").disabled=!qa.length;let n=mn.filter(e=>be?.occurrences.get(e.id).pinned);K("space-note").textContent=`Camera target \xB7 ${qi}${n.length?` \xB7 \u25A0 ${n.map(pn).join(", ")} pinned`:""}`}function Ju(){qa.push({units:ai,origin:fo,reference:[...Mr],spaceOwner:an,destination:qi,inspectedId:Si,inspectionScope:ji,hits:br,hitPath:Sr,position:Et.position.toArray(),target:Ht.target.toArray(),quaternion:Et.quaternion.toArray(),near:Et.near,far:Et.far})}function Yu(){an=null,fo=[0,0,0],ai=be.enriched?Lp(Fu(Pe.particles).radius):1,qi="Study space"}function Cp(n,e){an=null,Mr=[...Pe.frame.reference],cs=[0,0,0],fo=[...n],e>0&&(ai=Lp(e))}function sD({kind:n,id:e}){if(Ju(),n==="field"){let t=be.fields.get(e),i=[...t.members.keys()].map(s=>be.particles.get(s)),r=i.reduce((s,o)=>Math.max(s,Math.hypot(...o.position.map((a,c)=>a-t.position[c]))),0);Cp(t.position,r),qi=`Inclusive centre \xB7 ${lo(be,t)}`,Un(),Er(i,[0,0,0])}else{let t=be.occurrences.get(e),i=be.particles.get(e);Si=e,ji="occurrence";let r=[...be.connectors.values()].filter(s=>s.parent===e);if(r.length)ai=Lp(r.reduce((s,o)=>Math.max(s,Math.hypot(...o.offset)),0)),an=e,qi=`Local space \xB7 ${pn(t)}`,Un(),Er($i,[0,0,0]);else{let s=be.connectors.get(e),o=s&&Math.hypot(...s.offset);Cp(i.position,o),qi=`Occurrence \xB7 ${pn(t)} \xB7 no exposed child offsets`,Un(),Er([i],[0,0,0])}}po()}function oD(){let n=Hi.fields.filter(i=>i.radius!==null);if(!n.length)return;Ju();let e=n[0].field.position,t=n.reduce((i,r)=>Math.max(i,Math.hypot(...r.field.position.map((s,o)=>s-e[o]))+r.radius),0);Cp(e,t),qi="Field auras",Un(),Vv(n.map(({field:i,radius:r})=>({position:xr(i.position),radius:r/ai}))),po()}function aD(){let n=qa.pop();n&&(Np(),{units:ai,origin:fo,spaceOwner:an,destination:qi}=n,Mr=n.reference,cs=ao(Mr,Pe.frame.reference),Si=n.inspectedId,ji=n.inspectionScope,br=n.hits.filter(e=>be.particles.has(e)),Sr=n.hitPath,Et.position.fromArray(n.position),Ht.target.fromArray(n.target),Et.near=n.near,Et.far=n.far,Et.updateProjectionMatrix(),Ht.update(),Et.position.fromArray(n.position),Et.quaternion.fromArray(n.quaternion),Ht.target.fromArray(n.target),Un(),po())}function Wv(n){return n&&typeof n=="object"&&(Object.values(n).forEach(Wv),Object.freeze(n)),n}function qv(n,e=!1){let t=n.snapshot,i=be?.enriched&&n.enriched&&Va(Pe)===Va(t),r=K("level").value,s=e?Mr:t.frame.reference;if(Pe=Wv(t),be=n,os=lv(Pe),!i)Rn.clear(),bi.clear(),ss.clear(),Si=null,ji="occurrence",qu=new za,qa.length=0;else for(let o of Rn.keys()){let a=be.occurrences.get(o);a&&Rn.set(o,a)}e?an&&!be.particles.has(an)&&Yu():(Gi=null,qa.length=0,Yu()),br=[],Sr=[],Mr=[...s],cs=ao(Mr,Pe.frame.reference),document.querySelector("main").classList.toggle("reviewing",be.enriched),K("review").hidden=K("back").hidden=K("space-note").hidden=!be.enriched,K("tick-label").hidden=!Xi.review,Xi.review&&(K("tick-view").value=String(Wa)),be.enriched||(Hi=null,Pp.update({fields:[],overlaps:[],tails:[],pinned:[],selected:[]})),K("capture-title").textContent=Pe.capture.label||"Untitled study",K("capture-meta").replaceChildren();for(let[o,a]of Object.entries({Schema:"HCP snapshot v1",Study:Pe.capture.study,Generation:Pe.capture.generation,Tick:`${Pe.capture.tick} \xB7 ${Pe.capture.phase}`,...Pe.execution&&{Backend:Pe.execution.backend,Execution:Pe.execution.mode},...Pe.numerics&&{Numerics:`${Pe.numerics.profile} \xB7 body Q${Pe.numerics.body_fraction_bits} \xB7 default field Q${Pe.numerics.field_fraction_bits}`},...Pe.execution?.comparisons.length&&{"Comparison precision":`${Pe.execution.comparisons.length} comparisons \xB7 retained fraction bits ${[...new Set(Pe.execution.comparisons.map(c=>c.fraction_bits))].sort((c,l)=>c-l).join(", ")}`},...!be.enriched&&{Inspection:"Field membership and folded contents unavailable"},"Double frame reference":Pe.frame.reference.join(", "),"Captured camera target":Pe.frame.camera_target.join(", "),...Bv()&&{"Display offset":`${cs.join(", ")} (objects shifted; camera unchanged)`},Coordinates:"Reference-local \xB7 operative model units"}))Xa(K("capture-meta"),o,a);K("level").replaceChildren(new Option("All captured levels",""));for(let o of[...os.keys()].sort((a,c)=>a-c))K("level").add(new Option(`LoD ${o}`,String(o)));e?r!==""&&os.has(Number(r))&&(K("level").value=r):(K("exposure").value="",K("search").value=""),K("empty").hidden=!0,K("frame-all").disabled=!1,K("focus").disabled=!1,ho()||Op(),Un(),e||Er(Pe.particles),po(),ls()}function Xv(n,e=!1){Xi=n,Wa=n.captures.length-1,K("tick-view").replaceChildren(...n.captures.map((t,i)=>new Option(String(BigInt(t.snapshot.capture.tick)+n.tickOffset),String(i)))),qv(n.captures[Wa],e)}var Uv="hcp-viewport-poll-ms",jv=typeof window.showDirectoryPicker=="function",Yv=location.protocol==="http:"&&["127.0.0.1","localhost"].includes(location.hostname)&&new URLSearchParams(location.search).has("live"),lt=null,Zv=0,Kv={get:()=>{try{return localStorage.getItem(Uv)}catch{return null}},set:n=>{try{localStorage.setItem(Uv,String(n))}catch{}}},cD=n=>n<6e4?`${Math.floor(n/1e3)} s`:`${Math.floor(n/6e4)} min ${Math.floor(n%6e4/1e3)} s`;function ls(){let n=lt,e=Date.now(),t=n?gv({paused:n.paused,error:n.error,missing:n.missing,hasCapture:!!n.last,idleMs:e-n.changedAt,intervalMs:n.interval}):"STATIC";if(K("mode").textContent=t,K("mode").dataset.mode=t,K("pause").disabled=K("stop").disabled=!n,K("pause").textContent=n?.paused?"Resume":"Pause",K("live-status").replaceChildren(),n)for(let[r,s]of Object.entries({[n.http?"Source URL":"Folder"]:n.name,State:t,"Latest file":n.missing?"latest.json not found; waiting":n.checks?"latest.json":"Not yet checked","Applied tick":n.last?`${n.last.capture.tick} \xB7 ${n.last.capture.phase}`:"None yet","Last change":n.changedAt?new Date(n.changedAt).toLocaleTimeString():"None yet","Since last change":n.changedAt?cD(e-n.changedAt):"None yet","Last check":n.checkedAt?new Date(n.checkedAt).toLocaleTimeString():"None yet","Checks \xB7 captures applied":`${n.checks} \xB7 ${n.applied}`}))Xa(K("live-status"),r,s);if(!Pe)return;let i=`tick ${Pe.capture.tick} \xB7 actual model radii \xB7 ${Pe.particles.length} objects${Bv()?" \xB7 display offset":""}`;K("frame-note").textContent=Xi.review?`RETAINED REVIEW \xB7 study tick ${BigInt(Pe.capture.tick)+Xi.tickOffset} \xB7 ${Pe.particles.length.toLocaleString()} exposed \xB7 ${be.occurrences.size.toLocaleString()} declared`:n?n.last?`${t} CAPTURE \xB7 ${i} \xB7 polling ${n.name}/latest.json every ${n.interval} ms \xB7 colour ranges per capture`:`STATIC CAPTURE (opened file) \xB7 ${i} \xB7 watching ${n.name}, ${t.toLowerCase()}`:`STATIC CAPTURE \xB7 ${i}`}function Jv(n){clearTimeout(n.timer),n.timer=setTimeout(()=>Bp(n),n.interval)}async function Bp(n){if(lt!==n||n.paused||n.busy)return;n.busy=!0,++n.checks,n.checkedAt=Date.now();let e=!1;try{let t;try{t=await n.read(n.stamp),n.missing=!1}catch(u){if(u?.name!=="NotFoundError")throw u;n.missing=!0,n.error=null,n.stamp=null,n.racing=0,lt===n&&Wi();return}if(!t){n.racing=0;return}let i=await t.text();if(n.racing=0,lt!==n||n.paused)return;n.stamp=t.stamp,e=!0;let r=performance.now(),s=Mp(i),o=performance.now()-r;if(!Dt)throw new Error("WebGL renderer is unavailable.");let a=s.captures.at(-1),c=fv(n.last??Pe,a.snapshot),l=c!=="same"||s.review!==Xi?.review||a.enriched!==be?.enriched||a.connectors.size!==be?.connectors.size||be?.enriched&&Va(Pe)!==Va(a.snapshot);l&&(Zu=o,Xv(s,c!=="replace"&&a.enriched===be?.enriched)),(l||!n.last)&&(n.last=a.snapshot,n.changedAt=Date.now(),++n.applied),n.error=null,Wi()}catch(t){if(e||(n.stamp=null),t?.name==="NotReadableError"&&++n.racing<=3)return;lt===n&&(n.error=t.message,Wi(`Could not read latest.json: ${t.message}${n.last?` Capture at tick ${n.last.capture.tick} remains displayed.`:Pe?" Previous capture remains displayed.":""} Still watching.`))}finally{lt===n&&(n.busy=!1,n.paused||Jv(n),ls())}}function zp(){lt&&(clearTimeout(lt.timer),clearInterval(Zv),lt=null,Wi(),ls())}function Qv(n){return async e=>{let t=await(await n.getFileHandle("latest.json")).getFile(),i=pv(t);return i===e?null:{stamp:i,text:()=>t.text()}}}async function lD(n){let t=await fetch("latest.json",{headers:n===null?{}:{"If-None-Match":n},cache:"no-store",credentials:"omit",mode:"same-origin"});if(t.status===304)return null;if(t.status===404)throw new DOMException("Waiting for latest.json","NotFoundError");if(!t.ok)throw new Error(`HTTP ${t.status} reading the live snapshot`);return{stamp:t.headers.get("ETag"),text:()=>t.text()}}function Vp(n,e,t=!1){zp(),Zv=setInterval(ls,1e3);let i=lt={read:n,name:e,http:t,interval:ku(K("interval").value),paused:!1,busy:!1,racing:0,timer:0,stamp:null,last:null,checks:0,applied:0,changedAt:0,checkedAt:0,missing:!1,error:null};Wi(),ls(),Bp(i)}K("interval").value=ku(Kv.get());K("interval").addEventListener("change",()=>{let n=ku(K("interval").value,lt?.interval??xp);K("interval").value=n,Kv.set(n),lt&&(lt.interval=n,!lt.paused&&!lt.busy&&Jv(lt),ls())});K("pause").addEventListener("click",()=>{lt&&(lt.paused=!lt.paused,lt.racing=0,clearTimeout(lt.timer),lt.paused?ls():Bp(lt))});K("stop").addEventListener("click",zp);var ex=()=>Vp(lD,location.origin,!0);Yv?(K("watch").textContent="Watch live feed",K("live-note").textContent="This page checks for completed snapshots at the interval below.",K("watch").addEventListener("click",ex)):jv?K("watch").addEventListener("click",async()=>{try{let n=await window.showDirectoryPicker({mode:"read"});Vp(Qv(n),n.name)}catch(n){n?.name!=="AbortError"&&Wi(`Could not watch folder: ${n.message}`)}}):(K("watch").disabled=!0,K("live-note").textContent="Watching a folder needs the File System Access API (Chromium-based browsers on a secure page, including a local file). This browser does not provide it. Open snapshot still works.",K("watch").title="Not supported in this browser; Open snapshot still works.");K("file").addEventListener("change",async n=>{let e=++Tp,t=n.target.files?.[0];if(t){try{let i=await t.text(),r=performance.now(),s=Mp(i),o=performance.now()-r;if(e!==Tp)return;if(!Dt)throw new Error("WebGL renderer is unavailable.");Zu=o,zp(),Xv(s),Wi()}catch(i){e===Tp&&Wi(`Could not load ${t.name}: ${i.message}${Pe?" Previous capture remains displayed.":""}`)}n.target.value=""}});for(let n of["level","exposure"])K(n).addEventListener("change",()=>Un());K("search").addEventListener("input",()=>Un());K("point-size").addEventListener("input",()=>Un());K("colour-mode").addEventListener("change",()=>{!ho()&&Pe&&Op(),Un()});K("frame-all").addEventListener("click",()=>{Pe&&(be.enriched&&!an&&fo.some(n=>n!==0)&&(Ju(),Yu(),Un()),Er($i),po())});K("frame-selection").addEventListener("click",()=>{if(!be)return;let n=[...Rn.keys()].map(e=>be.particles.get(e)).filter(Boolean);n.length?Er(n):Gi&&Er([Gi])});K("focus").addEventListener("click",()=>{Pe&&(be.enriched&&(Ju(),Yu(),Un(),qi="Captured study focus",po()),Er(Pe.particles,xr(Pe.frame.camera_target)))});K("back").addEventListener("click",aD);K("frame-auras").addEventListener("click",oD);K("threshold").value="1";for(let n of["threshold","tail-enabled","tail-length"])K(n).addEventListener("input",Ya);K("inspection-scope").addEventListener("change",()=>{ji=K("inspection-scope").value,Za()});K("tick-view").addEventListener("change",()=>{Wa=Number(K("tick-view").value),qv(Xi.captures[Wa],!0)});try{Dt=new Zl({antialias:!0,alpha:!0}),Dt.setPixelRatio(Math.min(devicePixelRatio,2)),Dt.outputColorSpace=Qt,Wu.prepend(Dt.domElement),Ht=new zu(Et,Dt.domElement),Ht.addEventListener("change",()=>{Xu===null&&as!==null&&Np(),wr()}),Dt.domElement.addEventListener("wheel",()=>{Xu=Et.position.distanceTo(Ht.target)},{capture:!0,passive:!0}),Dt.domElement.addEventListener("wheel",iD,{passive:!0}),new ResizeObserver(Lv).observe(Wu),Lv();let n=new Ko,e=new Re,t=new D,i;Dt.domElement.addEventListener("pointerdown",r=>{i=[r.clientX,r.clientY]}),Dt.domElement.addEventListener("pointerup",r=>{if(!Pe||!An||!i||Math.hypot(r.clientX-i[0],r.clientY-i[1])>4||r.button!==0)return;let s=Dt.domElement.getBoundingClientRect();e.set((r.clientX-s.left)/s.width*2-1,-(r.clientY-s.top)/s.height*2+1),n.setFromCamera(e,Xn);let o=n.ray.direction.transformDirection(Xn.matrixWorldInverse),a=[];for(let c=0;c<mn.length;++c){An.getMatrixAt(c,uo),t.setFromMatrixPosition(uo).applyMatrix4(Xn.matrixWorldInverse);let l=-t.z;if(l<Xn.near||l>Xn.far)continue;let u=t.z/o.z,d=uo.elements[0];Math.abs(o.x*u-t.x)<=d&&Math.abs(o.y*u-t.y)<=d&&a.push({depth:l,i:c})}a.sort((c,l)=>c.depth-l.depth||l.i-c.i),br=[...new Set(a.map(({i:c})=>mn[c].id))],Sr=[],be.enriched&&$v(),be.enriched&&br.length>1?Ku():Fp(br[0])})}catch(n){Wi(`WebGL could not start: ${n.message}`)}Yv&&Dt&&ex();window.HCPViewport={inspect:()=>({snapshot:Pe?structuredClone(Pe):null,matched:$i.map(n=>n.id),drawn:mn.map((n,e)=>{let t=new dt;An.getMatrixAt(e,t);let i=new D,r=new D,s=new yn;t.decompose(i,s,r);let o=new Je;An.getColorAt(e,o);let a=i.clone().project(Xn),c=Dt.domElement.getBoundingClientRect();return{id:n.id,position:i.toArray(),radius:r.x,baseColour:Rp(n),colour:"#"+o.getHexString(Qt),screen:{x:c.left+(a.x+1)*c.width/2,y:c.top+(1-a.y)*c.height/2,z:a.z}}}),selected:Gi?.id??null,ranges:os?[...os]:[],outline:oi.visible?{position:oi.position.toArray(),radius:oi.scale.x}:null,triangles:Dt?.info.render.triangles??0,displayed_distance:Ht?Xn.position.distanceTo(Ht.target):null,camera:{position:Et.position.toArray(),target:Ht?.target.toArray()},display:{reference:[...Mr],shift:[...cs]},metrics:{parse_ms:Zu,build_ms:Ip,render_submit_ms:Dp},watch:{supported:jv,secure:isSecureContext,mode:K("mode").textContent,active:!!lt,paused:lt?.paused??null,interval:lt?.interval??null,checks:lt?.checks??0,applied:lt?.applied??0,error:lt?.error??null,missing:lt?.missing??null},renderer:Dt?.getContext().getParameter(Dt.getContext().VERSION)??null}),review:()=>be?.enriched?{tick:String(BigInt(Pe.capture.tick)+Xi.tickOffset),selected:[...Rn.keys()],inspected:Si,inspectionScope:ji,hits:[...br],hitPath:[...Sr],space:an,units:ai,fields:Hi.fields.map(({field:n,radius:e,point:t,representable:i})=>({id:n.comparison,mass:n.mass,position:n.position,point:t,radius:e,representable:i,members:[...n.members]})),overlaps:Hi.overlaps.map(({ids:n,kind:e})=>({ids:n,kind:e})),trailsVisible:Hi.tailEnabled,tracked:Hi.targets.map(n=>({kind:n.kind,id:n.id,ticks:qu.observations(n).map(e=>String(e.tick))})),tails:Hi.tails.map(({kind:n,id:e,result:t})=>({kind:n,id:e,result:t&&{...t,tick:String(t.tick),estimate:t.estimate&&{...t.estimate,previousTick:String(t.estimate.previousTick),elapsed:String(t.estimate.elapsed)},recorded:t.recorded.map(i=>String(i.tick))}}))}:null,watchWith:(n,e="test source")=>Vp(Qv(n),e)};})();
/*! For license information please see viewer.bundle.js.LEGAL.txt */
