-- Viz study atlas. Lean 4.8, no external dependencies.
-- Each @ line is a catalogue record. Code blocks share preceding declarations.
namespace Viz
variable {A B C D : Type}

--@ I.1.1|D|Множества и включение|Множество задаётся предикатом. $S \subseteq T$ означает, что из $S(x)$ следует $T(x)$ для всякого $x$.|Возьмём $x$ из $S$.~Доказательство включения преобразует свидетельство $S(x)$ в свидетельство $T(x)$.|S|T|U
def Sub (s t : A → Prop) := ∀ x, s x → t x
theorem subTrans {s t u : A → Prop} (h : Sub s t) (k : Sub t u) : Sub s u :=
  fun x hx => k x (h x hx)

--@ I.1.2|L|Пересечение и объединение|Включение в пересечение равносильно двум включениям.|Разложим пару доказательств на проекции.~В обратную сторону для одного элемента соединим два свидетельства.|S|A|B
def union (s t : A → Prop) := fun x => s x ∨ t x
theorem meet (s t u : A → Prop) : Sub s (fun x => t x ∧ u x) ↔ Sub s t ∧ Sub s u :=
  ⟨fun h => ⟨fun x a => (h x a).1, fun x a => (h x a).2⟩,
   fun h x a => ⟨h.1 x a, h.2 x a⟩⟩

--@ I.1.3|D|Эквивалентность и фактор|Отношение эквивалентности рефлексивно, симметрично и транзитивно. Проекция в фактор склеивает эквивалентные точки.|Образуем тип классов эквивалентности.~Если $x$ и $y$ связаны, их образы равны по правилу факторизации.|S|S/\sim|Q
def classes (s : Setoid A) := Quotient s
theorem sameClass (s : Setoid A) (x y : A) (h : s.r x y) :
    Quotient.mk s x = Quotient.mk s y := Quotient.sound h

--@ I.2.1|D|Композиция функций|Стрелки $f$ и $g$ с общей промежуточной областью дают $x \mapsto g(f(x))$. Скобки в тройной композиции несущественны.|Вычислим значение на $x$.~Обе расстановки скобок дают $h(g(f(x)))$.|A|B|C
theorem compAssoc (f : A → B) (g : B → C) (h : C → D) :
    h ∘ (g ∘ f) = (h ∘ g) ∘ f := rfl

--@ I.2.2|L|Инъекция и левый обратный|Если $g \circ f = \mathrm{id}$, то $f$ инъективна.|Пусть $f(x) = f(y)$. Применим $g$ к обеим частям.~Заменим $g(f(x))$ и $g(f(y))$ на $x$ и $y$.|A|B|A
def Inj (f : A → B) := ∀ x y, f x = f y → x = y
def Onto (f : A → B) := ∀ y, ∃ x, f x = y
theorem leftInv (f : A → B) (g : B → A) (h : ∀ x, g (f x) = x) : Inj f :=
  fun x y e => (h x).symm.trans ((congrArg g e).trans (h y))

--@ I.2.3|L|Сюръекция и правый обратный|Если $f \circ g = \mathrm{id}$, то $f$ сюръективна.|Для $y$ выберем $x = g(y)$.~Проверка $f(x) = y$ даёт требуемый прообраз.|B|A|B
theorem rightInv (f : A → B) (g : B → A) (h : ∀ y, f (g y) = y) : Onto f :=
  fun y => ⟨g y,h y⟩
def Bij (f : A → B) := Inj f ∧ Onto f

--@ I.2.4|T|Мономорфизмы в $\mathrm{Set}$|Инъективность равносильна сокращению $f$ слева во всех парах параллельных функций.|При инъективности сократим $f$ поточечно.~В обратную сторону сравним постоянные функции из одноточечного множества.|T|A|B
theorem monoSet (f : A → B) :
    Inj f ↔ ∀ (T : Type) (u v : T → A), f ∘ u = f ∘ v → u = v :=
  ⟨fun h _ _ _ e => funext (fun x => h _ _ (congrFun e x)),
   fun h x y e => congrFun (h Unit (fun _ => x) (fun _ => y) (funext fun _ => e)) ()⟩

--@ I.2.5|T|Каноническая факторизация|Любая функция есть сюръекция на образ, за которой следует включение образа.|Образуем подтип значений, снабжённых свидетельством прообраза.~Отправим $x$ в пару из $f(x)$ и свидетельства $x$.~Проекция забывает свидетельство. Её композиция с первым отображением равна $f$.|A|\mathrm{im}f|B
theorem subEq {P : A → Prop} {x y : Subtype P} (h : x.val = y.val) : x = y := by
  cases x
  cases y
  cases h
  rfl
def Image (f : A → B) := {y : B // ∃ x, f x = y}
def ontoImage (f : A → B) (x : A) : Image f := ⟨f x,x,rfl⟩
theorem imageFactor (f : A → B) :
    Onto (ontoImage f) ∧ Inj (fun z : Image f => z.val) ∧
    (fun z : Image f => z.val) ∘ ontoImage f = f := by
  refine ⟨?_,fun _ _ h => subEq h,rfl⟩
  intro y
  obtain ⟨x,h⟩ := y.property
  exact ⟨x,subEq h⟩

--@ I.3.1|D|Категория|Для каждой пары объектов задан тип стрелок, для каждого объекта единица. Композиция ассоциативна и имеет эти единицы.|Сопоставим $A$ и $B$ тип $\mathrm{Hom}(A,B)$.~Соединим согласованные стрелки.~Проверим два закона единицы и ассоциативность.|A|B|C
structure Cat (O : Type) where
  Hom : O → O → Type
  id : (a : O) → Hom a a
  comp : {a b c : O} → Hom b c → Hom a b → Hom a c
  left : ∀ {a b} (f : Hom a b), comp (id b) f = f
  right : ∀ {a b} (f : Hom a b), comp f (id a) = f
  assoc : ∀ {a b c d} (h : Hom c d) (g : Hom b c) (f : Hom a b),
    comp h (comp g f) = comp (comp h g) f

--@ I.4.1|T|Единственность обратной стрелки|Левая и правая обратные к одной стрелке совпадают. Поэтому изоморфизм имеет ровно одну обратную.|Вставим тождество справа от левой обратной $g$.~Заменим тождество на $f \circ h$ и перенесём скобки.~Сократим $g \circ f$. Остаётся $h$.|A|B|A
theorem inverseUnique {O : Type} (K : Cat O) {a b : O}
    (f : K.Hom a b) (g h : K.Hom b a)
    (l : K.comp g f = K.id a) (r : K.comp f h = K.id b) : g = h := by
  calc
    g = K.comp g (K.id b) := (K.right g).symm
    _ = K.comp g (K.comp f h) := by rw [r]
    _ = K.comp (K.comp g f) h := K.assoc _ _ _
    _ = h := by rw [l,K.left]

--@ I.4.2|D|Мономорфизм и эпиморфизм|Мономорфизм сокращается слева, эпиморфизм справа. Определения говорят только о композициях.|Для моно сравним стрелки в область $f$.~Для эпи сравним стрелки из её кодомена.|T|A|B
def Mono {O : Type} (K : Cat O) {a b : O} (f : K.Hom a b) :=
  ∀ (t : O) (u v : K.Hom t a), K.comp f u = K.comp f v → u = v
def Epi {O : Type} (K : Cat O) {a b : O} (f : K.Hom a b) :=
  ∀ (t : O) (u v : K.Hom b t), K.comp u f = K.comp v f → u = v

--@ I.5.1|T|Начальный и конечный объекты|Из начального объекта выходит ровно одна стрелка в каждый объект. Любые два начальных объекта изоморфны.|Получим $f$ и $g$ из двух универсальных свойств.~Каждая из композиций является эндоморфизмом начального объекта.~Единица имеет тот же тип и потому совпадает с композицией.|I|J|I
def Unique (T : Type) := ∃ x : T, ∀ y : T, y = x
def Initial {O : Type} (K : Cat O) (a : O) := ∀ b, Unique (K.Hom a b)
def Terminal {O : Type} (K : Cat O) (a : O) := ∀ b, Unique (K.Hom b a)
theorem initIso {O : Type} (K : Cat O) {a b : O} (u : Initial K a) (v : Initial K b) :
    ∃ (f : K.Hom a b) (g : K.Hom b a), K.comp g f = K.id a ∧ K.comp f g = K.id b := by
  obtain ⟨f,_⟩ := u b
  obtain ⟨g,_⟩ := v a
  obtain ⟨_,i⟩ := u a
  obtain ⟨_,j⟩ := v b
  exact ⟨f,g,(i _).trans (i _).symm,(j _).trans (j _).symm⟩

--@ I.5.2|T|Произведение в $\mathrm{Set}$|Пара функций $f$ и $g$ из $T$ однозначно задаёт функцию $T \to A \times B$.|Строим $t \mapsto (f(t),g(t))$.~Проекции восстанавливают $f$ и $g$.~Две функции с такими проекциями равны поточечно.|A|A\times B|B
def pair (f : C → A) (g : C → B) (x : C) := (f x,g x)
theorem pairUnique (f : C → A) (g : C → B) (k : C → A × B)
    (h : ∀ t, (k t).1 = f t) (j : ∀ t, (k t).2 = g t) : k = pair f g :=
  funext fun t => Prod.ext (h t) (j t)

--@ I.5.3|T|Копроизведение в $\mathrm{Set}$|Отображения из $A$ и $B$ в $T$ однозначно продолжаются с помеченного объединения.|Определим значение по метке слагаемого.~Для единственности разберём обе возможные метки.|A|A\sqcup B|B
def copair (f : A → C) (g : B → C) : Sum A B → C
  | .inl x => f x
  | .inr y => g y
theorem sumUnique (f : A → C) (g : B → C) (k : Sum A B → C)
    (h : ∀ x, k (.inl x) = f x) (j : ∀ y, k (.inr y) = g y) :
    k = copair f g := by
  funext z
  cases z with
  | inl a => exact h a
  | inr b => exact j b

--@ II.1.1|D|Группа|Ассоциативная операция имеет единицу и двусторонние обратные. Абелева группа дополнительно коммутативна.|Отметим $e$ и элемент $x$.~Найдём $y$ с $xy = yx = e$.~Сравним две расстановки скобок.|G|G|G
structure Group (G : Type) where
  mul : G → G → G
  e : G
  inv : G → G
  assoc : ∀ a b c, mul (mul a b) c = mul a (mul b c)
  one : ∀ a, mul e a = a
  unit : ∀ a, mul a e = a
  left : ∀ a, mul (inv a) a = e
  right : ∀ a, mul a (inv a) = e
def Abelian (G : Group A) := ∀ a b, G.mul a b = G.mul b a

--@ II.1.2|L|Единственность единицы|Любая левая единица совпадает с единицей группы.|Вычислим произведение $u$ и $e$ по свойству $u$.~Вычислим его же по свойству $e$.|u|ue|e
theorem oneUnique (G : Group A) (u : A) (h : ∀ x, G.mul u x = x) : u = G.e :=
  (G.unit u).symm.trans (h G.e)

--@ II.1.3|L|Сокращение|Умножение слева на фиксированный элемент инъективно.|Из $ax = ay$ получим $a^{-1}(ax) = a^{-1}(ay)$.~Ассоциативность даёт $(a^{-1}a)x = (a^{-1}a)y$.~Убираем единицу.|G|G|G
theorem cancel (G : Group A) (a : A) : Inj (G.mul a) := by
  intro x y h
  have k := congrArg (G.mul (G.inv a)) h
  rwa [← G.assoc, ← G.assoc, G.left, G.one, G.one] at k

--@ II.1.4|L|Единственность обратного|Если $xy = e$, то $y = x^{-1}$.|Сравним $xy$ и $xx^{-1}$.~Сократим $x$ слева.|y|e|x^{-1}
theorem invUnique (G : Group A) (x y : A) (h : G.mul x y = G.e) :
    y = G.inv x := cancel G x _ _ (h.trans (G.right x).symm)

--@ II.1.5|D|Порядок элемента и группы|Порядок элемента есть наименьшее положительное $n$ с $x^n = e$, если оно существует. Порядок конечной группы есть число элементов.|Начинаем с $e$ и умножаем справа на $x$.~Первый возврат в $e$ задаёт длину цикла.|e|x|x^n
def power (G : Group A) (x : A) : Nat → A
  | 0 => G.e
  | n+1 => G.mul (power G x n) x
def HasOrder (G : Group A) (x : A) (n : Nat) :=
  0 < n ∧ power G x n = G.e ∧ ∀ m, 0 < m → power G x m = G.e → n ≤ m

--@ II.2.1|D|Симметрическая группа|Перестановки множества суть его биекции. Операция есть композиция.|Запишем взаимно обратные $f$ и $g$.~Обратная к композиции проходит те же стрелки в обратном порядке.|X|X|X
structure Perm (X : Type) where
  f : X → X
  g : X → X
  l : ∀ x, g (f x) = x
  r : ∀ x, f (g x) = x
def permComp (p q : Perm A) : Perm A :=
  ⟨p.f ∘ q.f, q.g ∘ p.g, fun x => by simp [Function.comp,p.l,q.l],
   fun x => by simp [Function.comp,p.r,q.r]⟩

--@ II.2.2|L|Классы вычетов|Остаток суммы зависит только от остатков слагаемых.|Заменим сумму суммой остатков по правилу редукции.~Подставим равенства остатков и вернёмся к исходной форме.|C_n|C_n|C_n
theorem residueAdd (a b c d n : Nat) (h : a%n=c%n) (k : b%n=d%n) :
    (a+b)%n=(c+d)%n := by
  rw [Nat.add_mod a b, Nat.add_mod c d, h, k]

--@ II.3.1|D|Гомоморфизм групп|Функция $f$ сохраняет операцию, если $f(xy) = f(x)f(y)$ для всех пар. Такие функции замкнуты относительно композиции.|Перенесём произведение через $f$.~Перенесём полученное произведение через $g$.|G|H|K
def Hom (G : Group A) (H : Group B) (f : A → B) :=
  ∀ x y, f (G.mul x y) = H.mul (f x) (f y)
theorem homComp (G : Group A) (H : Group B) (K : Group C)
    (f : A → B) (g : B → C) (h : Hom G H f) (j : Hom H K g) :
    Hom G K (g ∘ f) := fun x y => (congrArg g (h x y)).trans (j _ _)

--@ II.3.2|T|Образ единицы и обратного|Гомоморфизм переводит единицу в единицу, а обратный элемент в обратный к образу.|Из $f(e)f(e) = f(e)e$ сократим левый множитель.~Теперь $f(x)f(x^{-1}) = f(e) = e$.~Применим единственность обратного.|G|H|H
theorem homOne (G : Group A) (H : Group B) (f : A → B) (h : Hom G H f) :
    f G.e = H.e :=
  cancel H (f G.e) _ _ ((h _ _).symm.trans ((congrArg f (G.one _)).trans (H.unit _).symm))
theorem homInv (G : Group A) (H : Group B) (f : A → B) (h : Hom G H f) (x : A) :
    f (G.inv x) = H.inv (f x) := by
  apply invUnique
  rw [← h,G.right,homOne G H f h]

--@ II.3.3|L|Нулевой объект в $\mathrm{Grp}$|Между тривиальной группой и любой группой в каждом направлении ровно один гомоморфизм.|В тривиальную группу возможна лишь постоянная функция.~Из неё единица должна перейти в единицу.~Постоянная функция со значением $e$ сохраняет произведение.|0|G|0
theorem zeroHom (G : Group A) (H : Group B) : Hom G H (fun _ => H.e) :=
  fun _ _ => (H.one H.e).symm
theorem fromTrivial (G : Group Unit) (H : Group B) (f : Unit → B) (h : Hom G H f) :
    f = fun _ => H.e := funext fun _ => homOne G H f h
theorem toTrivial (f g : A → Unit) : f = g := funext fun _ => rfl

--@ II.3.4|T|Произведение групп|Для покомпонентной операции пара гомоморфизмов есть гомоморфизм. Единственность даёт произведение множеств.|Проверим первую координату на произведении.~Повторим для второй.~Равенство пар следует из равенства координат.|G|G\times H|H
theorem groupPair (T : Group C) (G : Group A) (H : Group B) (f : C → A) (g : C → B)
    (u : Hom T G f) (v : Hom T H g) (x y : C) :
    pair f g (T.mul x y) = (G.mul (f x) (f y), H.mul (g x) (g y)) :=
  Prod.ext (u x y) (v x y)

--@ II.4.1|T|Гомоморфизм и степени|Гомоморфизм сохраняет все неотрицательные степени.|Для нуля используем сохранение единицы.~Для шага раскроем $x^{n+1}$.~Перенесём произведение и применим индукционную гипотезу.|x|x^n|f(x)^n
theorem homPow (G : Group A) (H : Group B) (f : A → B) (h : Hom G H f) (x : A) (n : Nat) :
    f (power G x n) = power H (f x) n := by
  induction n with
  | zero => exact homOne G H f h
  | succ n ih => rw [power,power,h,ih]

--@ II.4.2|D|Циклическая группа|Группа циклична, если каждый элемент есть степень одного выбранного элемента или его обратного.|Выбираем $x$.~Обходим обе стороны цепочки степеней.~Проверяем, что охвачены все элементы.|e|x|G
def Cyclic (G : Group A) :=
  ∃ x, ∀ y, ∃ n, power G x n = y ∨ power G (G.inv x) n = y

--@ II.4.3|T|Обратная к изоморфизму|Обратная функция к биективному гомоморфизму сохраняет произведения.|К сравнению $g(xy)$ и $g(x)g(y)$ применим инъективную $f$.~Заменим $f(g(t))$ на $t$.~Обе стороны равны $xy$.|H|G|H
theorem invHom (G : Group A) (H : Group B) (f : A → B) (g : B → A)
    (h : Hom G H f) (i : Inj f) (r : ∀ x, f (g x) = x) : Hom H G g := by
  intro x y
  apply i
  rw [r,h,r,r]

--@ II.5.1|D|Свободная группа|Любая разметка образующих $A$ элементами $H$ единственным образом продолжается до гомоморфизма $F(A) \to H$.|Зафиксируем вложение генераторов $j$.~Продолжение $h$ должно удовлетворять $h(j(a)) = u(a)$.~Проверяем существование и единственность $h$.|A|F(A)|H
def Free (F : Group B) (j : A → B) :=
  ∀ (T : Type) (H : Group T) (u : A → T),
    ∃ h, Hom F H h ∧ h ∘ j = u ∧ ∀ k, Hom F H k → k ∘ j = u → k = h

--@ II.5.2|L|Сокращение в слове|Удаление соседней пары $x$ и $x^{-1}$ не меняет значения слова в группе.|Сгруппируем пару по ассоциативности.~Заменим её единицей.~Уберём единицу.|a|xx^{-1}|b
theorem reducePair (G : Group A) (a x b : A) :
    G.mul (G.mul a x) (G.mul (G.inv x) b) = G.mul a b := by
  rw [G.assoc,← G.assoc x,G.right,G.one]

--@ II.6.1|D|Подгруппы и пересечения|Подгруппа содержит единицу и замкнута по произведению и обращению. Пересечение подгрупп снова подгруппа.|Единица лежит во всех членах семейства.~Проверим замкнутость в каждом члене отдельно.|H|G|K
structure Subgroup (G : Group A) (s : A → Prop) : Prop where
  one : s G.e
  mul : ∀ x y, s x → s y → s (G.mul x y)
  inv : ∀ x, s x → s (G.inv x)
theorem intersect (G : Group A) (s : B → A → Prop) (h : ∀ i, Subgroup G (s i)) :
    Subgroup G (fun x => ∀ i, s i x) :=
  ⟨fun i => (h i).one, fun x y a b i => (h i).mul x y (a i) (b i),
    fun x a i => (h i).inv x (a i)⟩

--@ II.6.2|L|Прообраз подгруппы|Прообраз подгруппы по гомоморфизму есть подгруппа.|Проверим единицу по $f(e) = e$.~Перенесём произведение и обращение через $f$ и применим замкнутость в цели.|G|H|K
theorem preSub (G : Group A) (H : Group B) (f : A → B) (h : Hom G H f)
    (s : B → Prop) (k : Subgroup H s) : Subgroup G (fun x => s (f x)) := by
  constructor
  · rw [homOne G H f h]; exact k.one
  · intro x y a b; rw [h]; exact k.mul _ _ a b
  · intro x a; rw [homInv G H f h]; exact k.inv _ a

--@ II.6.3|D|Ядро и образ|Ядро $f$ состоит из прообразов единицы. Включение ядра универсально среди отображений, зануляемых $f$.|Из $f(g(t)) = e$ получаем элемент подтипа $\mathrm{ker} f$.~Проекция возвращает $g(t)$.~Единственность следует из равенства первых компонент.|K|G|H
def Kernel (H : Group B) (f : A → B) := {x : A // f x = H.e}
def liftKer (H : Group B) (f : A → B) (g : C → A) (h : ∀ t, f (g t) = H.e) :
    C → Kernel H f := fun t => ⟨g t,h t⟩
theorem liftUnique (H : Group B) (f : A → B) (u v : C → Kernel H f)
    (h : ∀ t, (u t).val = (v t).val) : u = v := funext fun t => subEq (h t)

--@ II.7.1|L|Нормальность ядра|Если $n$ принадлежит ядру $f$, то $gng^{-1}$ также принадлежит ядру.|Применим $f$ к трём множителям.~Заменим $f(n)$ на $e$ и $f(g^{-1})$ на $f(g)^{-1}$.~Сократим взаимно обратные.|N|G|H
def Normal (G : Group A) (s : A → Prop) :=
  Subgroup G s ∧ ∀ g n, s n → s (G.mul (G.mul g n) (G.inv g))
theorem kerConj (G : Group A) (H : Group B) (f : A → B) (h : Hom G H f)
    (g n : A) (k : f n = H.e) : f (G.mul (G.mul g n) (G.inv g)) = H.e := by
  rw [h,h,k,H.unit,homInv G H f h,H.right]

--@ II.7.2|T|Спуск на фактор|Функция, постоянная на классах, единственным образом проходит через фактор. Для групп классы задаёт нормальная подгруппа.|Зададим значение на классе через представителя.~Независимость от выбора есть условие постоянства.~Любой класс имеет представителя, что даёт единственность.|G|G/N|H
theorem descend (s : Setoid A) (f : A → B) (h : ∀ x y, s.r x y → f x = f y) :
    ∃ g : Quotient s → B, (∀ x, g (Quotient.mk s x) = f x) ∧
        ∀ k, (∀ x, k (Quotient.mk s x) = f x) → k = g := by
  refine ⟨Quotient.lift f h,fun _ => rfl,?_⟩
  intro k hk
  funext z
  exact Quotient.inductionOn z (fun x => hk x)

--@ II.8.1|T|Первая теорема об изоморфизме|Фактор по отношению $f(x) = f(y)$ биективно отображается на образ. В группах классы суть смежные классы ядра.|Значение $[x]$ отправляем в $f(x)$.~Равенство значений означает равенство классов.~У каждого элемента образа есть представитель.|G|G/K|\mathrm{im}f
def fiber (f : A → B) : Setoid A :=
  ⟨fun x y => f x = f y, ⟨fun _ => rfl,fun e => Eq.symm e,fun e d => Eq.trans e d⟩⟩
def induced (f : A → B) : Quotient (fiber f) → Image f :=
  Quotient.lift (ontoImage f) (fun _ _ h => subEq h)
theorem firstIso (f : A → B) : Bij (induced f) := by
  constructor
  · intro x y
    refine Quotient.inductionOn x ?_
    intro a
    refine Quotient.inductionOn y ?_
    intro b h
    exact Quotient.sound (congrArg (fun z : Image f => z.val) h)
  · intro y
    obtain ⟨x,h⟩ := y.property
    exact ⟨Quotient.mk _ x,subEq h⟩

--@ II.8.2|L|Смежные классы и подсчёт Лагранжа|Сдвиг $x \mapsto gx$ биективен из $H$ на $gH$. Разбиение конечной группы на такие классы даёт порядок группы как произведение индекса и порядка $H$.|Для элемента $gH$ существование прообраза следует из определения.~Единственность даёт сокращение слева.~Сложим мощности непересекающихся классов. В Lean проверена биекция сдвига.|H|gH|G
theorem cosetShift (G : Group A) (g : A) (s : A → Prop) :
    Bij (ontoImage (fun x : Subtype s => G.mul g x.val)) := by
  constructor
  · intro x y e
    exact subEq (cancel G g _ _ (congrArg Subtype.val e))
  · exact (imageFactor _).1

--@ II.9.1|D|Действие, орбита и стабилизатор|Единица действует тождественно, а произведение действует композицией. Орбита содержит все $gx$, стабилизатор состоит из $g$ с $gx = x$.|Выберем $x$.~Проследим образы $x$ при действии всех $g$.~Оставим элементы, фиксирующие $x$.|G|X|X
structure Action (G : Group A) (X : Type) where
  act : A → X → X
  one : ∀ x, act G.e x = x
  mul : ∀ g h x, act (G.mul g h) x = act g (act h x)
def orbit {G : Group A} (a : Action G B) (x y : B) := ∃ g, a.act g x = y
def stabilizer {G : Group A} (a : Action G B) (x : B) (g : A) := a.act g x = x

--@ II.9.2|T|Теорема Кэли|Группа действует на себе левыми сдвигами. Представление сдвигами инъективно.|Операция группы удовлетворяет аксиомам действия.~Сдвиг на $g^{-1}$ обратен сдвигу на $g$.~Равные сдвиги совпадают на $e$, значит равны их множители.|G|S_G|G
def translation (G : Group A) (g : A) : Perm A :=
  ⟨G.mul g,G.mul (G.inv g),fun x => by rw [← G.assoc,G.left,G.one],
    fun x => by rw [← G.assoc,G.right,G.one]⟩
theorem cayley (G : Group A) : Inj (translation G) := by
  intro g h e
  have a : G.mul g G.e = G.mul h G.e := congrArg (fun p : Perm A => p.f G.e) e
  rwa [G.unit,G.unit] at a
theorem translationMul (G : Group A) (g h x : A) :
    G.mul (G.mul g h) x = G.mul g (G.mul h x) := G.assoc _ _ _

--@ II.10.1|D|Групповой объект|Во всякой категории с конечными произведениями аксиомы группы задаются коммутативными диаграммами. В $\mathrm{Set}$ их можно проверить на элементах.|Умножение имеет источник $G \times G$, единица идёт из терминального объекта.~Сравним два пути от тройки к произведению.~В $\mathrm{Set}$ равенство путей есть поточечная ассоциативность.|G^3|G^2|G
theorem assocDiagram (G : Group A) :
    (fun p : A × A × A => G.mul (G.mul p.1 p.2.1) p.2.2) =
    (fun p : A × A × A => G.mul p.1 (G.mul p.2.1 p.2.2)) :=
  funext fun p => G.assoc p.1 p.2.1 p.2.2

--@ III.1.1|D|Кольцо с единицей|Аддитивная группа коммутативна. Ассоциативное умножение имеет единицу и дистрибутивно с обеих сторон.|Разделим данные на сложение и умножение.~Свяжем операции двумя дистрибутивностями.|R|R^2|R
structure Ring (R : Type) where
  add : Group R
  comm : Abelian add
  mul : R → R → R
  one : R
  assoc : ∀ a b c, mul (mul a b) c = mul a (mul b c)
  left : ∀ a, mul one a = a
  right : ∀ a, mul a one = a
  dist : ∀ a b c, mul a (add.mul b c) = add.mul (mul a b) (mul a c)
  distR : ∀ a b c, mul (add.mul a b) c = add.mul (mul a c) (mul b c)

--@ III.1.2|L|Поглощение нулём|Для любого элемента кольца $a$ выполнено $a\cdot 0 = 0$.|Рассмотрим $a(0+0)$.~Дистрибутивность даёт $a0 + a0 = a0 + 0$.~Сократим первое слагаемое.|0|a0|0
theorem mulZero (R : Ring A) (a : A) : R.mul a R.add.e = R.add.e :=
  homOne R.add R.add (R.mul a) (R.dist a)

--@ III.1.3|D|Делители нуля и область целостности|В ненулевом коммутативном кольце без делителей нуля из $ab = 0$ следует $a = 0$ или $b = 0$.|Исключим нулевое кольцо.~Потребуем коммутативность.~Проверим каждое произведение, равное нулю.|a|ab|b
def Domain (R : Ring A) :=
  R.one ≠ R.add.e ∧ (∀ a b, R.mul a b = R.mul b a) ∧
  ∀ a b, R.mul a b = R.add.e → a = R.add.e ∨ b = R.add.e

--@ III.1.4|T|Обратимые элементы и поля|Поле является областью целостности.|Если $a = 0$, вывод готов.~Иначе выберем обратный к $a$ и домножим $ab = 0$ слева.~Ассоциативность и поглощение нулём дают $b = 0$.|a|ab|b
def UnitOf (R : Ring A) (a : A) := ∃ b, R.mul b a = R.one ∧ R.mul a b = R.one
def Field (R : Ring A) :=
  R.one ≠ R.add.e ∧ (∀ a b, R.mul a b = R.mul b a) ∧ ∀ a, a ≠ R.add.e → UnitOf R a
theorem fieldDomain (R : Ring A) (h : Field R) : Domain R := by
  refine ⟨h.1,h.2.1,?_⟩
  intro a b e
  by_cases ha : a = R.add.e
  · exact Or.inl ha
  obtain ⟨u,i,_⟩ := h.2.2 a ha
  have eq := congrArg (R.mul u) e
  rw [← R.assoc,i,R.left,mulZero] at eq
  exact Or.inr eq

--@ III.1.5|D|Многочлены и вычисление|Конечный список коэффициентов от младшего к старшему вычисляется схемой Горнера. При добавлении $a$ слева получается $a + x\cdot p(x)$.|Пустой список даёт $0$.~Вычислим хвост.~Умножим результат на $x$ и прибавим свободный член.|R[x]|R|R
def eval (R : Ring A) (x : A) : List A → A
  | [] => R.add.e
  | a :: cs => R.add.mul a (R.mul x (eval R x cs))

--@ III.2.1|D|Морфизмы колец|Унитальный гомоморфизм сохраняет сложение, произведение и единицу. Сохранение нуля следует автоматически.|Применим аддитивность.~Используем лемму об образе единицы аддитивной группы.|R|S|T
structure RingHom (R : Ring A) (S : Ring B) (f : A → B) : Prop where
  add : Hom R.add S.add f
  mul : ∀ x y, f (R.mul x y) = S.mul (f x) (f y)
  unit : f R.one = S.one
theorem mapZero (R : Ring A) (S : Ring B) (f : A → B) (h : RingHom R S f) :
    f R.add.e = S.add.e := homOne _ _ _ h.add

--@ III.2.2|T|Левое регулярное представление|Элемент $r$ определяется аддитивным эндоморфизмом $x \mapsto rx$. Произведение переходит в композицию.|Аддитивность следует из дистрибутивности.~Сравним операторы в точке $1$.~Ассоциативность отождествляет композицию с умножением.|R|End(R)|R
theorem regular (R : Ring A) : Inj R.mul ∧
    (∀ a, Hom R.add R.add (R.mul a)) ∧ ∀ a b, R.mul (R.mul a b) = R.mul a ∘ R.mul b := by
  refine ⟨?_,R.dist,fun a b => funext (R.assoc a b)⟩
  intro a b h
  have j := congrFun h R.one
  rwa [R.right,R.right] at j

--@ III.3.1|L|Идеал как ядро|Ядро гомоморфизма колец является двусторонним идеалом.|Как ядро аддитивного отображения оно образует подгруппу.~Проверим замкнутость при умножении слева и справа, используя образы произведений и нуль.|I|R|S
def Ideal (R : Ring A) (I : A → Prop) :=
  Subgroup R.add I ∧ (∀ a x, I x → I (R.mul a x)) ∧ ∀ a x, I x → I (R.mul x a)
theorem kernelIdeal (R : Ring A) (S : Ring B) (f : A → B) (h : RingHom R S f) :
    Ideal R (fun x => f x = S.add.e) := by
  have zeroSub : Subgroup S.add (fun x => x = S.add.e) := by
    constructor
    · rfl
    · intro a b ha hb; rw [ha,hb,S.add.one]
    · intro x e; rw [e]; exact (invUnique S.add _ _ (S.add.one S.add.e)).symm
  refine ⟨preSub _ _ _ h.add _ zeroSub,?_,?_⟩
  · intro a x e; rw [h.mul,e,mulZero]
  · intro a x e; rw [h.mul,e]; exact homOne S.add S.add (fun y => S.mul y (f a)) (fun u v => S.distR u v _)

--@ III.3.2|T|Факторкольцо и образ|Классы по ядру гомоморфизма колец отождествляются с его образом, произведение представителей не зависит от выбора.|Отождествим элементы с одинаковыми образами.~Если поменять оба представителя, образы произведений останутся равны.~Применим биекцию первой теоремы об изоморфизме.|R|R/I|S
theorem ringFactor (R : Ring A) (S : Ring B) (f : A → B) (h : RingHom R S f) :
    Bij (induced f) ∧ ∀ x y u v, f x = f u → f y = f v → f (R.mul x y) = f (R.mul u v) :=
  ⟨firstIso f,fun x y u v a b => by rw [h.mul,h.mul,a,b]⟩

--@ III.4.1|D|Главный идеал и PID|В коммутативной области главных идеалов каждый идеал порождён одним элементом.|Для идеала $I$ выбирается элемент $a$.~Проверяем в обе стороны условие $x \in I$ тогда и только тогда, когда $x = ra$.|a|R|I
def Principal (R : Ring A) (I : A → Prop) := ∃ a, ∀ x, I x ↔ ∃ r, R.mul r a = x
def PID (R : Ring A) := Domain R ∧ ∀ I, Ideal R I → Principal R I

--@ III.4.2|D|Простые и максимальные идеалы|Простой идеал собственный и поглощает один из множителей каждого лежащего в нём произведения. Максимальный не допускает большего собственного идеала.|Проверим, что единица не лежит в $I$.~Для простоты рассмотрим произведение.~Для максимальности рассмотрим промежуточный идеал.|I|J|R
def Prime (R : Ring A) (I : A → Prop) :=
  Ideal R I ∧ ¬ I R.one ∧ ∀ x y, I (R.mul x y) → I x ∨ I y
def Maximal (R : Ring A) (I : A → Prop) :=
  Ideal R I ∧ ¬ I R.one ∧ ∀ J, Ideal R J → Sub I J → ¬ J R.one → Sub J I

--@ III.4.3|T|Простой идеал из области|Если цель гомоморфизма коммутативных колец есть область целостности, ядро простое.|Ядро является идеалом и не содержит $1$.~Если $ab$ в ядре, то $f(a)f(b) = 0$.~В области один образ равен нулю.|R|R/I|D
theorem primeKer (R : Ring A) (S : Ring B) (f : A → B) (h : RingHom R S f) (d : Domain S) :
    Prime R (fun x => f x = S.add.e) := by
  refine ⟨kernelIdeal _ _ _ h,fun e => d.1 (h.unit.symm.trans e),?_⟩
  intro a b e
  exact d.2.2 _ _ ((h.mul a b).symm.trans e)

--@ III.5.1|D|Левый модуль|Скалярное действие кольца на абелевой группе согласовано с произведением и единицей, дистрибутивно по обоим аргументам.|Фиксируем скаляр и получаем аддитивный оператор.~Последовательное применение двух операторов соответствует произведению скаляров.|R|M|M
structure ModOver (R : Ring A) (M : Type) where
  add : Group M
  comm : Abelian add
  smul : A → M → M
  lin : ∀ a, Hom add add (smul a)
  sum : ∀ a b x, smul (R.add.mul a b) x = add.mul (smul a x) (smul b x)
  prod : ∀ a b x, smul (R.mul a b) x = smul a (smul b x)
  unit : ∀ x, smul R.one x = x

--@ III.5.2|L|Линейное отображение и ядро|Ядро линейного отображения устойчиво относительно скаляров.|Запишем $f(rx) = r f(x)$.~При $f(x) = 0$ остаётся $r0$.~Аддитивность действия даёт $r0 = 0$.|K|M|N
def Linear {R : Ring A} (M : ModOver R B) (N : ModOver R C) (f : B → C) :=
  Hom M.add N.add f ∧ ∀ a x, f (M.smul a x) = N.smul a (f x)
theorem kerSmul {R : Ring A} (M : ModOver R B) (N : ModOver R C) (f : B → C)
    (h : Linear M N f) (a : A) (x : B) (e : f x = N.add.e) :
    f (M.smul a x) = N.add.e := by
  rw [h.2,e]
  exact homOne _ _ _ (N.lin a)

--@ III.5.3|T|Фактор модуля|Отображение на образ индуцирует биекцию по классам ядра. Скалярное действие не зависит от выбора представителя.|Проверим независимость $rx$ для двух представителей.~Воспользуемся канонической биекцией по слоям.|M|M/K|N
theorem modFactor {R : Ring A} (M : ModOver R B) (N : ModOver R C) (f : B → C)
    (h : Linear M N f) : Bij (induced f) ∧
    ∀ a x y, f x = f y → f (M.smul a x) = f (M.smul a y) :=
  ⟨firstIso f,fun a x y e => by rw [h.2,h.2,e]⟩

--@ III.6.1|T|Конечная прямая сумма|Аддитивное отображение из пары модулей определяется ограничениями на обе координатные оси.|Разложим $(x,y)$ в сумму $(x,0)$ и $(0,y)$.~Применим аддитивность.~Подставим оба ограничения.|A|A\oplus B|B
theorem biproduct (G : Group A) (H : Group B) (K : Group C) (f : A × B → C)
    (h : ∀ x y u v, f (G.mul x u,H.mul y v) = K.mul (f (x,y)) (f (u,v))) (x : A) (y : B) :
    f (x,y) = K.mul (f (x,H.e)) (f (G.e,y)) := by
  have e := h x H.e G.e y
  rwa [G.unit,H.one] at e

--@ III.6.2|D|Нётеров модуль|Условие обрыва возрастающих цепей требует стабилизации каждой последовательности вложенных подмодулей.|Задаём подмодули $S_n$ и включения $S_n \subseteq S_{n+1}$.~Ищем $N$, после которого все члены равны $S_n$ при $n = N$.|M_1|M_2|M_n
def Submodule {R : Ring A} (M : ModOver R B) (s : B → Prop) :=
  Subgroup M.add s ∧ ∀ a x, s x → s (M.smul a x)
def Noetherian {R : Ring A} (M : ModOver R B) :=
  ∀ S : Nat → B → Prop, (∀ n, Submodule M (S n)) → (∀ n, Sub (S n) (S (n+1))) →
    ∃ n, ∀ m, n ≤ m → S n = S m

--@ III.7.1|D|Комплекс и точность|В комплексе $g \circ f = 0$. В точной последовательности в дополнение к этому каждый элемент ядра $g$ поднимается по $f$.|Для каждого $x$ проверим $g(f(x)) = 0$.~Для каждого $y$ из ядра найдём $x$ с $f(x) = y$.|A|B|C
def ComplexAt (f : A → B) (g : B → C) (zero : C) := ∀ x, g (f x) = zero
def Exact (f : A → B) (g : B → C) (zero : C) :=
  ∀ y, (∃ x, f x = y) ↔ g y = zero
theorem exactCriterion (f : A → B) (g : B → C) (z : C) :
    Exact f g z ↔ ComplexAt f g z ∧ ∀ y, g y = z → ∃ x, f x = y :=
  ⟨fun h => ⟨fun x => (h _).mp ⟨x,rfl⟩,fun y => (h y).mpr⟩,
   fun h y => ⟨fun ⟨x,e⟩ => e ▸ h.1 x,h.2 y⟩⟩

--@ III.7.2|T|Короткая точная последовательность|Включение ядра и сюръекция на образ задают короткую точную последовательность.|Включение подтипа инъективно.~Показать точность в середине означает предъявить свидетельство $f(x) = 0$.~Отображение на образ сюръективно по построению.|K|G|\mathrm{im}f
theorem shortExact (G : Group A) (H : Group B) (f : A → B) (h : Hom G H f) :
    Inj (fun z : Kernel H f => z.val) ∧
    Exact (fun z : Kernel H f => z.val) (ontoImage f) (ontoImage f G.e) ∧ Onto (ontoImage f) := by
  refine ⟨fun _ _ e => subEq e,?_,(imageFactor f).1⟩
  intro y
  constructor
  · rintro ⟨z,rfl⟩
    exact subEq (z.property.trans (homOne G H f h).symm)
  · intro e
    have eq : f y = f G.e := congrArg (fun z : Image f => z.val) e
    exact ⟨⟨y,eq.trans (homOne G H f h)⟩,rfl⟩

--@ III.7.3|D|Коядро|В модулях коядро $f$ есть проекция на фактор по образу. В группах требуется нормальное замыкание образа.|Рассмотрим проекцию $q$, зануляющую $f$.~От любого $h$, зануляющего $f$, потребуем разложения $h = k \circ q$.~Сюръективность $q$ обеспечивает единственность $k$.|A|B|Q
theorem factorUnique (q : B → C) (h : Onto q) (u v : C → D)
    (e : u ∘ q = v ∘ q) : u = v := by
  funext y
  obtain ⟨x,rfl⟩ := h y
  exact congrFun e x

--@ III.7.4|D|Гомология комплекса|В модуле циклы образуют ядро исходящего дифференциала, границы образ входящего. Гомология есть фактор циклов по границам.|Проверим, что каждая граница есть цикл.~Явно вложим границы в циклы.~Для точности требуется сюръективность этого вложения.|B_n|Z_n|H_n
def cycles (g : B → C) (z : C) := {y : B // g y = z}
def boundary (f : A → B) (g : B → C) (z : C) (h : ComplexAt f g z) :
    Image f → cycles g z :=
  fun y => ⟨y.val,by obtain ⟨x,e⟩ := y.property; exact e ▸ h x⟩

--@ III.7.5|L|Лемма о змее: построение связующей стрелки|В коммутативной диаграмме с точными строками элемент ядра правой стрелки поднимается наверх в середину и затем вниз в образ левой нижней стрелки.|Выберем подъём $b$ для $c$.~По коммутативности его нижний образ лежит в ядре следующей стрелки.~Точность даёт $a$. Для связующей стрелки берут класс $a$ в коядре.|B|B'|A'
theorem snakeLift {E F : Type} (p : B → C) (i : D → E) (q : E → F)
    (v : B → E) (w : C → F) (z : F) (surj : Onto p) (ex : Exact i q z)
    (square : ∀ b, q (v b) = w (p b)) (c : C) (hc : w c = z) :
    ∃ b a, p b = c ∧ i a = v b := by
  obtain ⟨b,hb⟩ := surj c
  obtain ⟨a,ha⟩ := (ex (v b)).mpr (by rw [square,hb,hc])
  exact ⟨b,a,hb,ha⟩

--@ A.1.1|D|Порядок, модуль и расстояние|В упорядоченном поле сдвиг сохраняет порядок, а произведение неотрицательных элементов неотрицательно. Расстояние равно модулю разности.|Определим модуль как максимум $x$ и $-x$.~Применим его к $x - y$. В Lean выписаны операции для этой формулы.|x|0|y
def absValue (le : A → A → Prop) [DecidableRel le] (neg : A → A) (x : A) :=
  if le x (neg x) then neg x else x
def distance (le : A → A → Prop) [DecidableRel le] (neg : A → A) (sub : A → A → A) (x y : A) :=
  absValue le neg (sub x y)

--@ A.1.2|D|Грани и полнота|Супремум есть наименьшая верхняя грань. Полнота требует его существования для непустого ограниченного сверху множества.|Проверим, что $s$ не меньше любого $x$ из множества.~Сравним $s$ с произвольной верхней гранью.~Для инфимума обратим порядок.|S|s|M
def Upper (le : A → A → Prop) (s : A → Prop) (b : A) := ∀ x, s x → le x b
def Sup (le : A → A → Prop) (s : A → Prop) (b : A) :=
  Upper le s b ∧ ∀ c, Upper le s c → le b c
def Inf (le : A → A → Prop) := Sup (fun x y => le y x)
def CompleteOrder (le : A → A → Prop) :=
  ∀ s, (∃ x, s x) → (∃ b, Upper le s b) → ∃ b, Sup le s b

--@ A.1.3|T|Единственность супремума|Две наименьшие верхние грани одного множества совпадают.|Поскольку $b$ является верхней гранью, $a \le b$.~Аналогично $b \le a$.~Применим антисимметричность.|a|S|b
theorem supUnique (le : A → A → Prop) (anti : ∀ a b, le a b → le b a → a = b)
    (s : A → Prop) (a b : A) (u : Sup le s a) (v : Sup le s b) :
    a = b := anti a b (u.2 b v.1) (v.2 a u.1)

--@ A.1.4|L|Приближение к супремуму|Для каждого $b$ строго ниже супремума найдётся элемент множества, превосходящий $b$.|Предположим, что нет такого элемента.~Тогда $b$ уже верхняя грань.~Минимальность супремума противоречит $b < \mathrm{sup} S$.|b|x|s
theorem approximate (le : A → A → Prop) (s : A → Prop) (a b : A)
    (h : Sup le s a) (l : ¬ le a b) : ∃ x, s x ∧ ¬ le x b := by
  apply Classical.byContradiction
  intro hn
  apply l
  apply h.2
  intro x hx
  exact Classical.byContradiction (fun n => hn ⟨x,hx,n⟩)

--@ A.1.5|T|Вложенные отрезки|У убывающей последовательности непустых замкнутых ограниченных отрезков есть общая точка.|Каждый правый конец ограничивает все левые концы сверху.~По полноте возьмём супремум левых концов.~Он лежит между концами каждого отрезка.|a_n|s|b_n
theorem nested (le : A → A → Prop) (complete : CompleteOrder le) (a b : Nat → A)
    (cross : ∀ i j, le (a i) (b j)) : ∃ x, ∀ n, le (a n) x ∧ le x (b n) := by
  let S := fun x => ∃ i, a i = x
  have ub : ∀ j, Upper le S (b j) := by
    rintro j x ⟨i,rfl⟩
    exact cross i j
  obtain ⟨x,h⟩ := complete S ⟨a 0,0,rfl⟩ ⟨b 0,ub 0⟩
  exact ⟨x,fun n => ⟨h.1 _ ⟨n,rfl⟩,h.2 _ (ub n)⟩⟩

--@ A.2.1|D|Последовательность и предел|Для каждой окрестности предела все члены некоторого хвоста лежат в ней. На прямой достаточно интервалов радиуса $\varepsilon > 0$.|Выбираем окрестность $U$.~Находим номер $N$, зависящий от $U$.~Проверяем все $n \ge N$.|x_n|U|L
def Eventually (p : Nat → Prop) := ∃ N, ∀ n, N ≤ n → p n
def Limit (near : A → (A → Prop) → Prop) (x : Nat → A) (a : A) :=
  ∀ U, near a U → Eventually (fun n => U (x n))
theorem tails (p q : Nat → Prop) (a : Eventually p) (b : Eventually q) :
    Eventually (fun n => p n ∧ q n) := by
  obtain ⟨i,h⟩ := a
  obtain ⟨j,k⟩ := b
  exact ⟨max i j,fun n hn => ⟨h n (Nat.le_trans (Nat.le_max_left _ _) hn),
    k n (Nat.le_trans (Nat.le_max_right _ _) hn)⟩⟩

--@ A.2.2|T|Единственность предела|В пространстве с разделимыми непересекающимися окрестностями точек предел единственен.|Если пределы различны, выберем непересекающиеся окрестности.~Пересечём два хвоста.~Первый член общего хвоста лежит в обеих окрестностях, противоречие.|U|x_n|V
def Separated (near : A → (A → Prop) → Prop) := ∀ a b, a ≠ b →
  ∃ U V, near a U ∧ near b V ∧ ∀ z, U z → V z → False
theorem limitUnique (near : A → (A → Prop) → Prop) (sep : Separated near)
    (x : Nat → A) (a b : A) (u : Limit near x a) (v : Limit near x b) : a = b := by
  apply Classical.byContradiction
  intro n
  obtain ⟨U,V,i,j,d⟩ := sep a b n
  obtain ⟨k,h⟩ := tails _ _ (u U i) (v V j)
  exact d _ (h k (Nat.le_refl k)).1 (h k (Nat.le_refl k)).2

--@ A.2.3|T|Зажатая последовательность|Если $u \le x \le v$ и крайние последовательности сходятся к $L$, то $x$ сходится к $L$. Достаточно проверять выпуклые окрестности.|Выберем интервал вокруг $L$.~Оба края попадают в него на общем хвосте.~По выпуклости туда попадает $x$.|u_n|x_n|v_n
theorem squeeze (near : A → (A → Prop) → Prop) (le : A → A → Prop)
    (a : A) (u x v : Nat → A) (lu : Limit near u a) (lv : Limit near v a)
    (bounds : ∀ n, le (u n) (x n) ∧ le (x n) (v n))
    (convex : ∀ U, near a U → ∀ i j k, U i → U k → le i j → le j k → U j) :
    Limit near x a := by
  intro U hU
  obtain ⟨N,h⟩ := tails _ _ (lu U hU) (lv U hU)
  exact ⟨N,fun n hn => convex U hU _ _ _ (h n hn).1 (h n hn).2 (bounds n).1 (bounds n).2⟩

--@ A.2.4|T|Монотонная сходимость|Неубывающая последовательность с супремумом $L$ сходится к $L$. Окрестности проверяем на интервалах.|Внутри интервала выберем нижний порог $b < L$.~Найдём $x_n$ выше порога.~Все последующие значения лежат между $x_n$ и $L$.|b|x_n|L
theorem monotoneLimit (le : A → A → Prop) (near : A → (A → Prop) → Prop)
    (x : Nat → A) (a : A) (h : Sup le (fun y => ∃ i, x i = y) a)
    (mono : ∀ i j, i ≤ j → le (x i) (x j))
    (interval : ∀ U, near a U → ∃ b, ¬ le a b ∧ ∀ u v, ¬ le u b → le u v → le v a → U v) :
    Limit near x a := by
  intro U hU
  obtain ⟨b,l,k⟩ := interval U hU
  obtain ⟨_,⟨n,rfl⟩,hn⟩ := approximate le _ a b h l
  exact ⟨n,fun j hj => k _ _ hn (mono n j hj) (h.1 _ ⟨j,rfl⟩)⟩

--@ A.2.5|L|Подпоследовательность|Переход к индексам $k(n) \ge n$ сохраняет предел. В частности, это верно для строго возрастающих натуральных индексов.|Для $U$ выберем $N$ исходной последовательности.~При $n \ge N$ имеем $k(n) \ge n \ge N$.~Значит, $x$ с индексом $k(n)$ принадлежит $U$.|n|k(n)|x_k
theorem subseq (near : A → (A → Prop) → Prop) (x : Nat → A) (a : A)
    (k : Nat → Nat) (inc : ∀ n, n ≤ k n) (h : Limit near x a) : Limit near (x ∘ k) a := by
  intro U hU
  obtain ⟨N,hN⟩ := h U hU
  exact ⟨N,fun n hn => hN _ (Nat.le_trans hn (inc n))⟩

--@ A.2.6|T|Критерий Коши|Вещественная последовательность сходится тогда и только тогда, когда она фундаментальна.|Необходимость. Для заданной точности возьмём окрестность радиуса $\varepsilon /2$.~На хвосте оба члена лежат в ней.~По неравенству треугольника они ближе, чем $\varepsilon$.~Достаточность. Хвост при $\varepsilon = 1$ ограничен. Добавление конечного начала сохраняет ограниченность.~По Больцано — Вейерштрассу выберем подпоследовательность с пределом $a$.~Для $\varepsilon > 0$ возьмём хвост с попарными расстояниями меньше $\varepsilon /2$ и на нём член подпоследовательности в $\varepsilon /2$ от $a$. Помогает неравенство треугольника.|x_n|x_k|a
def Cauchy (close : B → A → A → Prop) (x : Nat → A) :=
  ∀ e, ∃ N, ∀ m n, N ≤ m → N ≤ n → close e (x m) (x n)
theorem limitCauchy (near : A → (A → Prop) → Prop) (close : B → A → A → Prop)
    (x : Nat → A) (a : A) (h : Limit near x a)
    (small : ∀ e, ∃ U, near a U ∧ ∀ u v, U u → U v → close e u v) : Cauchy close x := by
  intro e
  obtain ⟨U,hU,k⟩ := small e
  obtain ⟨N,hN⟩ := h U hU
  exact ⟨N,fun m n i j => k _ _ (hN m i) (hN n j)⟩

theorem cauchyWithCluster (near : A → (A → Prop) → Prop) (close : B → A → A → Prop)
    (x : Nat → A) (a : A) (h : Cauchy close x)
    (cluster : ∀ U, near a U → ∀ N, ∃ n, N ≤ n ∧ U (x n))
    (small : ∀ U, near a U → ∃ e V, near a V ∧ ∀ u v, close e u v → V v → U u) :
    Limit near x a := by
  intro U hu
  obtain ⟨e,V,hv,add⟩ := small U hu
  obtain ⟨N,p⟩ := h e
  obtain ⟨n,hn,q⟩ := cluster V hv N
  exact ⟨N,fun m hm => add _ _ (p m n hm hn) q⟩

theorem cauchyCriterion (near : A → (A → Prop) → Prop) (close : B → A → A → Prop)
    (x : Nat → A)
    (small : ∀ a e, ∃ U, near a U ∧ ∀ u v, U u → U v → close e u v)
    (transfer : ∀ a U, near a U → ∃ e V, near a V ∧ ∀ u v, close e u v → V v → U u)
    (cluster : Cauchy close x → ∃ a, ∀ U, near a U → ∀ N, ∃ n, N ≤ n ∧ U (x n)) :
    (∃ a, Limit near x a) ↔ Cauchy close x := by
  constructor
  · rintro ⟨a, h⟩
    exact limitCauchy near close x a h (small a)
  · intro h
    obtain ⟨a, ha⟩ := cluster h
    exact ⟨a, cauchyWithCluster near close x a h ha (transfer a)⟩

--@ A.3.1|D|Предел функции|Для каждой окрестности значения $L$ найдётся окрестность точки $a$, из которой все точки кроме $a$ переходят в первую.|Фиксируем интервал вокруг $L$.~Подбираем симметричный интервал вокруг $a$.~Значение функции в самой точке не проверяем.|a|x|L
def FunctionLimit (u : A → (A → Prop) → Prop) (v : B → (B → Prop) → Prop)
    (f : A → B) (a : A) (b : B) :=
  ∀ V, v b V → ∃ U, u a U ∧ ∀ x, U x → x ≠ a → V (f x)

--@ A.3.2|T|Переход к пределу по Гейне|Если предел функции равен $L$, то вдоль любой сходящейся к $a$ последовательности, не принимающей $a$, образы сходятся к $L$.|Возьмём окрестность $L$ и соответствующую окрестность $a$.~Выберем хвост последовательности внутри неё.~Используем отсутствие совпадений с $a$.|x_n|a|L
theorem heine (u : A → (A → Prop) → Prop) (v : B → (B → Prop) → Prop)
    (f : A → B) (a : A) (b : B) (h : FunctionLimit u v f a b)
    (x : Nat → A) (hx : Limit u x a) (n : ∀ i, x i ≠ a) : Limit v (f ∘ x) b := by
  intro V hV
  obtain ⟨U,hU,k⟩ := h V hV
  obtain ⟨N,hN⟩ := hx U hU
  exact ⟨N,fun i hi => k _ (hN i hi) (n i)⟩

--@ A.3.3|D|Непрерывность в точке|Прообраз каждой окрестности $f(a)$ является окрестностью $a$.|Выбираем $V$ около $f(a)$.~Вычисляем прообраз $V$.~Проверяем, содержит ли он окрестность $a$.|a|f|f(a)
def ContinuousAt (u : A → (A → Prop) → Prop) (v : B → (B → Prop) → Prop)
    (f : A → B) (a : A) := ∀ V, v (f a) V → u a (fun x => V (f x))

--@ A.3.4|T|Непрерывность композиции|Если $f$ непрерывна в $a$ и $g$ непрерывна в $f(a)$, то $g \circ f$ непрерывна в $a$.|Потянем окрестность результата назад вдоль $g$.~Потянем полученную окрестность назад вдоль $f$.~Двойной прообраз совпадает с прообразом композиции.|A|B|C
theorem continuousComp (u : A → (A → Prop) → Prop) (v : B → (B → Prop) → Prop)
    (w : C → (C → Prop) → Prop) (f : A → B) (g : B → C) (a : A)
    (h : ContinuousAt u v f a) (k : ContinuousAt v w g (f a)) :
    ContinuousAt u w (g ∘ f) a := fun V hV => h _ (k V hV)

--@ A.4.1|D|Открытые множества и окрестности|Окрестность содержит открытое множество, содержащее точку. Открытое множество есть окрестность каждой своей точки.|Выбираем точку $x$ в $U$.~Берём само $U$ как открытое свидетельство.~Получаем окрестность $x$.|x|U|X
def Near (op : (A → Prop) → Prop) (a : A) (U : A → Prop) :=
  ∃ V, op V ∧ V a ∧ Sub V U
theorem openNear (op : (A → Prop) → Prop) (U : A → Prop) (h : op U) (x : A) (p : U x) :
    Near op x U := ⟨U,h,p,fun _ e => e⟩

--@ A.4.2|D|Внутренность и замыкание|Внутренность состоит из точек с окрестностью внутри множества. Для замыкания каждая окрестность должна пересекать множество.|Возьмём $x$ из $S$.~В любой окрестности $x$ пересечение содержит $x$.~Следовательно $S$ содержится в замыкании.|U|S|X
def interior (op : (A → Prop) → Prop) (S : A → Prop) := fun x => Near op x S
def closure (op : (A → Prop) → Prop) (S : A → Prop) :=
  fun x => ∀ U, Near op x U → ∃ y, U y ∧ S y
theorem inClosure (op : (A → Prop) → Prop) (S : A → Prop) : Sub S (closure op S) := by
  rintro x hx U ⟨V,_,p,h⟩
  exact ⟨x,h x p,hx⟩

--@ A.4.3|T|Замкнутость и пределы|Предел сходящейся последовательности из замкнутого множества лежит в нём.|Предположим, что предел вне $F$.~Открытое дополнение является окрестностью предела.~Хвост должен одновременно лежать в $F$ и вне $F$.|F|x_n|L
def Closed (op : (A → Prop) → Prop) (S : A → Prop) := op (fun x => ¬ S x)
theorem closedLimit (op : (A → Prop) → Prop) (S : A → Prop) (h : Closed op S)
    (x : Nat → A) (a : A) (hx : ∀ i, S (x i)) (lim : Limit (Near op) x a) : S a := by
  apply Classical.byContradiction
  intro n
  obtain ⟨N,k⟩ := lim _ (openNear op _ h a n)
  exact k N (Nat.le_refl N) (hx N)

--@ A.4.4|D|Относительная топология|Открытое в $D$ множество есть пересечение $D$ с некоторым открытым в окружающем пространстве множеством.|Выбираем открытое $U$ на прямой.~Ограничиваем его на $D$.~Включение $D$ в прямую имеет открытый прообраз $U$.|D|X|U
def Relative (op : (A → Prop) → Prop) (D : A → Prop) (V : Subtype D → Prop) :=
  ∃ U, op U ∧ ∀ x : Subtype D, V x ↔ U x.val
theorem inclContinuous (op : (A → Prop) → Prop) (D U : A → Prop) (h : op U) :
    Relative op D (fun x => U x.val) := ⟨U,h,fun _ => Iff.rfl⟩

--@ A.4.5|D|Компактность и покрытия|В каждом открытом покрытии компакта можно оставить конечное подпокрытие.|Представим покрытие семейством $U_i$.~Для каждого $x$ из $K$ найдём $i$ с $x \in U_i$.~Потребуем конечный список индексов, работающий для всех $x$.|K|U_i|X
def Compact (op : (A → Prop) → Prop) (K : A → Prop) :=
  ∀ (I : Type) (U : I → A → Prop), (∀ i, op (U i)) →
    (∀ x, K x → ∃ i, U i x) → ∃ l : List I, ∀ x, K x → ∃ i, i ∈ l ∧ U i x

--@ A.4.6|T|Непрерывный образ компакта|Если прообразы открытых открыты, образ любого компактного множества компактен.|Возьмём открытое покрытие образа.~Потянем его назад и выберем конечное подпокрытие $K$.~Те же индексы покрывают образ.|K|f(K)|Y
theorem compactImage (op : (A → Prop) → Prop) (oq : (B → Prop) → Prop)
    (K : A → Prop) (h : Compact op K) (f : A → B)
    (c : ∀ V, oq V → op (fun x => V (f x))) :
    Compact oq (fun y => ∃ x, K x ∧ f x = y) := by
  intro I U ho cover
  obtain ⟨l,p⟩ := h I (fun i x => U i (f x)) (fun i => c _ (ho i))
    (fun x hx => cover _ ⟨x,hx,rfl⟩)
  refine ⟨l,?_⟩
  rintro _ ⟨x,hx,rfl⟩
  exact p x hx


--@ A.1.6|T|Свойство Архимеда|Натуральные числа не ограничены сверху в вещественной прямой.|Иначе образ натуральных чисел имеет супремум $s$.~Число $s - 1$ меньше $s$, поэтому есть $n > s - 1$.~Но тогда $n + 1 > s$, вопреки определению грани.|s-1|n|s
theorem archimedes (le : A → A → Prop) (complete : CompleteOrder le)
    (n : Nat → A) (pred : A → A) (lt : ∀ s, ¬ le s (pred s))
    (shift : ∀ i s, le (n (i+1)) s → le (n i) (pred s)) :
    ¬ ∃ s, ∀ i, le (n i) s := by
  rintro ⟨b,hb⟩
  let S := fun x => ∃ i, n i = x
  have up : Upper le S b := by
    rintro _ ⟨i,rfl⟩
    exact hb i
  obtain ⟨s,h⟩ := complete S ⟨_,0,rfl⟩ ⟨_,up⟩
  apply lt s
  apply h.2
  rintro _ ⟨i,rfl⟩
  exact shift i s (h.1 _ ⟨i+1,rfl⟩)

--@ A.1.7|T|Плотность рациональных чисел|При $a < b$ найдутся целое $m$ и положительное натуральное $n$ с $a < m/n < b$.|По свойству Архимеда выберем $n$ с $1/n < b - a$.~Положим $m = \lfloor na\rfloor + 1$. Тогда $a < m/n \le a + 1/n$.~Правая граница меньше $b$.|a|m/n|b
theorem rationalBetween (lt le : A → A → Prop) (rat : Int → Nat → A)
    (a b : A) (grid : ∃ n : Nat, 0 < n ∧ ∃ c, lt c b ∧
        ∃ m, lt a (rat m n) ∧ le (rat m n) c)
    (trans : ∀ x y z, le x y → lt y z → lt x z) :
    ∃ n : Nat, 0 < n ∧ ∃ m, lt a (rat m n) ∧ lt (rat m n) b := by
  obtain ⟨n,hn,c,hc,m,l,r⟩ := grid
  exact ⟨n,hn,m,l,trans _ _ _ r hc⟩

--@ A.2.7|T|Теорема Больцано — Вейерштрасса|У ограниченной вещественной последовательности есть сходящаяся подпоследовательность.|В охватывающем отрезке выберем половину с бесконечным числом членов. Повторяем деление.~Общая точка вложенных отрезков существует. Длины стремятся к нулю, поэтому отрезки попадают в любую её окрестность.~На каждом шаге выберем член с индексом больше предыдущего. Для каждой окрестности весь хвост выбранных членов лежит в ней.|I_n|x_k|L
theorem shrinkLimit (near : A → (A → Prop) → Prop) (x : Nat → A) (a : A)
    (I : Nat → A → Prop) (k : Nat → Nat) (mem : ∀ n, I n (x (k n)))
    (nestedI : ∀ i j, i ≤ j → Sub (I j) (I i))
    (shrink : ∀ U, near a U → ∃ n, Sub (I n) U) : Limit near (x ∘ k) a := by
  intro U hU
  obtain ⟨n,h⟩ := shrink U hU
  exact ⟨n,fun j hj => h _ (nestedI n j hj _ (mem j))⟩

--@ A.2.9|T|Арифметика пределов|Для двух сходящихся последовательностей сумма и произведение сходятся к сумме и произведению пределов.|Сложение и умножение непрерывны как операции двух аргументов.~Для окрестности результата подберём окрестности аргументов.~Пересечём два хвоста, взяв больший из двух порогов.|x_n|y_n|L
theorem limitBinary (near : A → (A → Prop) → Prop) (op : A → A → A)
    (x y : Nat → A) (a b : A) (hx : Limit near x a) (hy : Limit near y b)
    (c : ∀ U, near (op a b) U → ∃ V W, near a V ∧ near b W ∧
        ∀ v w, V v → W w → U (op v w)) : Limit near (fun n => op (x n) (y n)) (op a b) := by
  intro U hu
  obtain ⟨V,W,hv,hw,p⟩ := c U hu
  obtain ⟨N,h⟩ := tails _ _ (hx V hv) (hy W hw)
  exact ⟨N,fun n hn => p _ _ (h n hn).1 (h n hn).2⟩

--@ A.3.5|T|Промежуточное значение|Непрерывная функция на $[a,b]$ принимает каждое значение между $f(a)$ и $f(b)$.|Пусть $f(a) < y < f(b)$. Возьмём супремум $s$ множества точек отрезка, где $f(x) \le y$.~При $f(s) < y$ непрерывность даёт точку справа от $s$ с тем же свойством, что невозможно.~При $f(s) > y$ интервал слева от $s$ не пересекает множество, вопреки свойству супремума. Остаётся равенство. Для убывающего порядка применим это к $-f$.|a|s|b
theorem valueAtCut (le : A → A → Prop) (S : A → Prop) (s : A) (cut : Sup le S s)
    (f : A → B) (y : B) (lt : B → B → Prop)
    (tri : lt (f s) y ∨ f s = y ∨ lt y (f s))
    (right : lt (f s) y → ∃ x, S x ∧ ¬ le x s)
    (left : lt y (f s) → ∃ b, ¬ le s b ∧ Upper le S b) : f s = y := by
  rcases tri with h|h|h
  · obtain ⟨x,hx,n⟩ := right h
    exact False.elim (n (cut.1 x hx))
  · exact h
  · obtain ⟨b,n,hb⟩ := left h
    exact False.elim (n (cut.2 b hb))

--@ A.4.7|T|Компактность отрезка|Любое открытое покрытие $[a,b]$ допускает конечное подпокрытие.|Если это неверно, хотя бы одна из двух половин не имеет конечного подпокрытия. Иначе объединим два конечных списка.~Повторяя выбор, получаем вложенные отрезки длины, стремящейся к нулю, и их общую точку $x$.~Элемент покрытия, содержащий $x$, содержит некоторый отрезок целиком. Одного индекса уже достаточно, противоречие.|I_n|x|U_i
theorem compactContradiction (U : B → A → Prop) (I : Nat → A → Prop) (x : A)
    (cover : ∃ i, U i x) (small : ∀ i, U i x → ∃ n, Sub (I n) (U i))
    (bad : ∀ n, ¬ ∃ l : List B, ∀ y, I n y → ∃ i, i ∈ l ∧ U i y) : False := by
  obtain ⟨i,h⟩ := cover
  obtain ⟨n,p⟩ := small i h
  exact bad n ⟨[i],fun y hy => ⟨i,by simp,p y hy⟩⟩


--@ I.2.6|T|Биекция и обратная функция|Биективность равносильна существованию двусторонней обратной функции.|В каждом слое по сюръективности есть элемент. Выберем его в качестве $g(y)$.~Инъективность даёт $g(f(x)) = x$, а выбор даёт $f(g(y)) = y$.~Обратно, левая обратная обеспечивает инъективность, правая обеспечивает сюръективность.|A|B|A
theorem inverseIff (f : A → B) :
    Bij f ↔ ∃ g : B → A, (∀ x, g (f x) = x) ∧ (∀ y, f (g y) = y) := by
  constructor
  · intro h
    let g := fun y => Classical.choose (h.2 y)
    have k : ∀ y, f (g y) = y := fun y => Classical.choose_spec (h.2 y)
    exact ⟨g,fun x => h.1 _ _ (k _),k⟩
  · rintro ⟨g,l,r⟩
    exact ⟨leftInv f g l,rightInv f g r⟩

--@ I.2.7|T|Эпиморфизмы в $\mathrm{Set}$|Эпиморфизмы множеств в точности сюръекции.|Для сюръекции равенство после композиции проверяет каждую точку цели.~В обратную сторону сравним предикат принадлежности образу и постоянную истину.~Они совпадают после композиции с $f$. Эпиморфность даёт их равенство всюду.|A|B|P
theorem epiSet (f : A → B) :
    Onto f ↔ ∀ (T : Type) (g h : B → T), g ∘ f = h ∘ f → g = h := by
  constructor
  · intro hf T g h e
    exact factorUnique f hf g h e
  · intro e y
    let g := fun b => ∃ a, f a = b
    have same : g ∘ f = (fun _ : B => True) ∘ f :=
      funext fun a => propext ⟨fun _ => trivial,fun _ => ⟨a,rfl⟩⟩
    exact Eq.mpr (congrFun (e Prop g _ same) y) trivial

--@ I.4.3|L|Композиция мономорфизмов|Последовательная композиция двух мономорфизмов мономорфна.|Перенесём скобки в равенстве $(gf)u = (gf)v$.~Сократим $g$, затем $f$.|A|B|C
theorem monoComp (K : Cat A) {a b c : A} (f : K.Hom a b) (g : K.Hom b c)
    (hf : Mono K f) (hg : Mono K g) : Mono K (K.comp g f) := by
  intro t u v h
  apply hf t
  apply hg t
  rwa [K.assoc,K.assoc]

--@ I.5.4|T|Универсальное свойство фактора|Функция, постоянная на классах, единственным образом проходит через множество классов.|На классе $x$ положим значение равным $f(x)$.~Совместимость делает выбор представителя несущественным.~Все классы имеют представителя, что доказывает единственность.|A|Q|B
theorem quotientUniversal (s : Setoid A) (f : A → B) (hf : ∀ a b, s.r a b → f a = f b) :
    ∃ g : Quotient s → B, (∀ a, g (Quotient.mk s a) = f a) ∧
      ∀ k : Quotient s → B, (∀ a, k (Quotient.mk s a) = f a) → k = g := by
  refine ⟨Quotient.lift f hf,fun _ => rfl,?_⟩
  intro k hk
  funext x
  exact Quotient.inductionOn x hk

--@ II.1.6|L|Обратный к произведению|Обращение произведения меняет порядок сомножителей.|Умножим $ab$ справа на $b^{-1}a^{-1}$.~После перегруппировки сократим сначала $b$ с $b^{-1}$, затем $a$ с $a^{-1}$.~Применим единственность обратного.|ab|e|b^{-1}a^{-1}
theorem invMul (G : Group A) (a b : A) :
    G.mul (G.inv b) (G.inv a) = G.inv (G.mul a b) := by
  apply invUnique
  rw [G.assoc,← G.assoc b,G.right,G.one,G.right]

--@ II.1.7|L|Порядок делит показатель|Если $x$ имеет порядок $d$ и $x^n = e$, то $d$ делит $n$.|Запишем $n = r + dq$, где $0 \le r < d$.~По правилу сложения показателей $x^n = x^r$, так как $x^d = e$.~Положительный $r$ противоречил бы минимальности $d$. Поэтому $r = 0$.|d|n|r
theorem powerAdd (G : Group A) (x : A) (m n : Nat) :
    power G x (m+n) = G.mul (power G x m) (power G x n) := by
  induction n with
  | zero => exact (G.unit _).symm
  | succ n ih => rw [Nat.add_succ,power,ih,G.assoc,power]
theorem orderDivides (G : Group A) (x : A) (d n : Nat)
    (h : HasOrder G x d) (k : power G x n = G.e) : d ∣ n := by
  have mul : ∀ q, power G x (d*q) = G.e := by
    intro q
    induction q with
    | zero => rfl
    | succ q ih => rw [Nat.mul_succ,powerAdd,ih,G.one,h.2.1]
  have r : power G x (n%d) = G.e := by
    conv at k => lhs; arg 3; rw [← Nat.mod_add_div n d]
    rwa [powerAdd,mul,G.unit] at k
  have z : n%d = 0 := by
    apply Classical.byContradiction
    intro hn
    exact Nat.not_le_of_lt (Nat.mod_lt n h.1) (h.2.2 _ (Nat.pos_of_ne_zero hn) r)
  exact Nat.dvd_of_mod_eq_zero z

--@ II.6.4|T|Критерий подгруппы|Непустое подмножество $H$ является подгруппой тогда и только тогда, когда для $x,y$ из $H$ элемент $xy^{-1}$ тоже лежит в $H$.|Выберем $x$ из $H$ и положим $y = x$. Получаем $e$.~Применение критерия к $e$ и $y$ даёт $y^{-1}$.~Подставим $y^{-1}$ вместо $y$. Обратная импликация следует из замкнутости.|H|e|G
theorem subgroupTest (G : Group A) (H : A → Prop) :
    Subgroup G H ↔ (∃ x, H x) ∧ ∀ x y, H x → H y → H (G.mul x (G.inv y)) := by
  constructor
  · intro h
    exact ⟨⟨_,h.one⟩,fun x y a b => h.mul _ _ a (h.inv y b)⟩
  · rintro ⟨⟨a,ha⟩,h⟩
    have e := h a a ha ha
    rw [G.right] at e
    have inv : ∀ y, H y → H (G.inv y) := by
      intro y hy
      have j := h _ _ e hy
      rwa [G.one] at j
    refine ⟨e,?_,inv⟩
    intro x y hx hy
    have j := h _ _ hx (inv y hy)
    rwa [← invUnique G _ _ (G.left y)] at j

--@ II.6.5|T|Инъективность по ядру|Гомоморфизм инъективен тогда и только тогда, когда его ядро тривиально.|Если $f$ инъективен, у единицы ровно один прообраз.~Если $f(x) = f(y)$, то $x^{-1}y$ принадлежит ядру.~Из $x^{-1}y = e$ получаем $x = y$.|K|G|H
theorem trivialKernel (G : Group A) (H : Group B) (f : A → B) (h : Hom G H f) :
    Inj f ↔ ∀ x, f x = H.e → x = G.e := by
  constructor
  · exact fun i x hx => i _ _ (hx.trans (homOne G H f h).symm)
  · intro k x y eq
    have m : f (G.mul (G.inv x) y) = H.e := by
      rw [h,homInv G H f h,eq,H.left]
    exact cancel G (G.inv x) _ _ ((G.left x).trans (k _ m).symm)

--@ II.6.6|D|Порождённая подгруппа|Подгруппа, порождённая $S$, есть пересечение всех подгрупп, содержащих $S$.|Всё $G$ входит в семейство.~Пересечение является подгруппой и содержит $S$.~Оно содержится в каждой подгруппе семейства.|S|H|G
def generated (G : Group A) (S : A → Prop) (x : A) :=
  ∀ H, Subgroup G H → Sub S H → H x
theorem generatedSub (G : Group A) (S : A → Prop) : Subgroup G (generated G S) :=
  ⟨fun _ h _ => h.one,fun x y a b H h k => h.mul x y (a H h k) (b H h k),
    fun x a H h k => h.inv x (a H h k)⟩


--@ III.7.6|T|Расщепление короткой точной последовательности|Если в короткой точной последовательности модулей $0 \to A \to B \to C \to 0$ у проекции $p$ есть линейное сечение $s$, то $B$ изоморфен $A \oplus C$.|Отправим $(a,c)$ в $i(a) + s(c)$. Линейность следует из линейности обеих стрелок.~Для $b$ положим $c = p(b)$. Разность $b - s(c)$ лежит в ядре $p$, так что равна $i(a)$.~В любом таком разложении $c$ восстанавливается проекцией, затем $a$ восстанавливается инъективностью $i$.|A|B|C
theorem splitDecomposition (M : Group B) (N : Group C)
    (i : A → B) (p : B → C) (s : C → B) (hi : Inj i) (hp : Hom M N p)
    (ex : Exact i p N.e) (sec : ∀ c, p (s c) = c) :
    Bij (fun v : A × C => M.mul (s v.2) (i v.1)) := by
  have recover (a : A) (c : C) : p (M.mul (s c) (i a)) = c := by
    rw [hp,sec,(ex _).mp ⟨a,rfl⟩,N.unit]
  constructor
  · rintro ⟨a,c⟩ ⟨b,d⟩ h
    change M.mul (s c) (i a) = M.mul (s d) (i b) at h
    have e := congrArg p h
    rw [recover,recover] at e
    subst d
    exact congrArg (fun x => (x,c)) (hi _ _ (cancel M _ _ _ h))
  · intro b
    have h : p (M.mul (M.inv (s (p b))) b) = N.e := by
      rw [hp,homInv M N p hp,sec,N.left]
    obtain ⟨a,ha⟩ := (ex _).mpr h
    refine ⟨(a,p b),?_⟩
    change M.mul (s (p b)) (i a) = b
    rw [ha,← M.assoc,M.right,M.one]

--@ III.6.3|D|Свободный модуль и базис|Модуль с базисом $e_i$ допускает единственное линейное продолжение любой функции из множества индексов в произвольный модуль над тем же кольцом.|Зададим образы базисных векторов.~На конечных линейных комбинациях образы вынуждены линейностью.~Существование и единственность продолжения выражают универсальное свойство.|I|F|M
def FreeModule {R : Ring A} (F : ModOver R B) (e : C → B) :=
  ∀ (T : Type) (M : ModOver R T) (v : C → T),
    ∃ f, Linear F M f ∧ (∀ i, f (e i) = v i) ∧
      ∀ g, Linear F M g → (∀ i, g (e i) = v i) → g = f

--@ III.5.4|L|Композиция линейных отображений|Композиция линейных отображений над одним кольцом линейна.|Аддитивность переходит к композиции гомоморфизмов.~Перенесём скаляр через внутреннее отображение, затем через внешнее.|M|N|P
theorem linearComp {R : Ring A} (M : ModOver R B) (N : ModOver R C) (P : ModOver R D)
    (f : B → C) (g : C → D) (hf : Linear M N f) (hg : Linear N P g) :
    Linear M P (g ∘ f) :=
  ⟨homComp M.add N.add P.add f g hf.1 hg.1,
   fun a x => (congrArg g (hf.2 a x)).trans (hg.2 a _)⟩

--@ III.3.3|L|Пересечение идеалов|Пересечение произвольного семейства двусторонних идеалов является двусторонним идеалом.|Как пересечение аддитивных подгрупп оно является аддитивной подгруппой.~Каждый идеал сохраняется при умножении на произвольный элемент кольца с обеих сторон.~Значит, оба произведения лежат в пересечении.|I|J|R
theorem idealIntersection (R : Ring A) (I : B → A → Prop) (h : ∀ i, Ideal R (I i)) :
    Ideal R (fun x => ∀ i, I i x) :=
  ⟨intersect R.add I (fun i => (h i).1),fun a x hx i => (h i).2.1 a x (hx i),
    fun a x hx i => (h i).2.2 a x (hx i)⟩

--@ III.2.3|T|Образ обратимого элемента|Унитальный гомоморфизм колец переводит обратимые элементы в обратимые.|Выберем двусторонний обратный $b$ к $a$.~Применим гомоморфизм к обоим произведениям $ab$ и $ba$.~Оба образа равны единице, значит $f(b)$ обратен к $f(a)$.|a|b|1
theorem unitMap (R : Ring A) (S : Ring B) (f : A → B) (h : RingHom R S f)
    (a : A) (u : UnitOf R a) : UnitOf S (f a) := by
  obtain ⟨b,l,r⟩ := u
  exact ⟨f b,by rw [← h.mul,l,h.unit],by rw [← h.mul,r,h.unit]⟩

--@ II.9.3|T|Орбита и стабилизатор|Точки орбиты $x$ взаимно однозначно соответствуют левым смежным классам по стабилизатору $x$.|Сравним $gx$ и $hx$, применив $h^{-1}$ к обеим точкам.~Равенство эквивалентно условию $h^{-1}g \in \mathrm{Stab}(x)$.~Получены в точности слои отображения $g \mapsto gx$. Фактор по слоям биективен образу.|G|G/H|X
theorem sameOrbitPoint (G : Group A) (a : Action G B) (x : B) (g h : A) :
    a.act g x = a.act h x ↔ stabilizer a x (G.mul (G.inv h) g) := by
  unfold stabilizer
  constructor
  · intro eq
    rw [a.mul,eq,← a.mul,G.left,a.one]
  · intro eq
    have t := congrArg (a.act h) eq
    rwa [← a.mul,← G.assoc,G.right,G.one] at t


--@ I.1.4|D|Дизъюнктное объединение|В дизъюнктном объединении элемент сохраняет метку исходного множества. Даже равные элементы двух копий множества различны.|Вложим левую копию с меткой $\mathrm{inl}$.~Вложим правую копию с меткой $\mathrm{inr}$.~Разные метки исключают совпадение.|A|A\sqcup B|B
theorem disjointTags (x : A) (y : B) : (Sum.inl x : Sum A B) ≠ Sum.inr y := by
  intro h
  cases h

--@ I.3.2|D|Противоположная категория|У противоположной категории те же объекты и обращённые стрелки. Произведение переходит в копроизведение.|Заменяем $\mathrm{Hom}(a,b)$ на $\mathrm{Hom}(b,a)$.~Меняем порядок композиции.~Левая и правая единицы меняются ролями, ассоциативность читается в обратном направлении.|C|C^{op}|C
def opposite (K : Cat A) : Cat A where
  Hom a b := K.Hom b a
  id := K.id
  comp g f := K.comp f g
  left f := K.right f
  right f := K.left f
  assoc h g f := (K.assoc f g h).symm

--@ I.4.4|T|Изоморфизм мономорфен и эпиморфен|У обратимой стрелки выполняется сокращение с обеих сторон.|Для сокращения слева применим обратную стрелку слева.~Для сокращения справа применим её справа.~Переносим скобки и убираем тождества.|A|B|A
theorem isoCancel (K : Cat A) {a b : A} (f : K.Hom a b) (g : K.Hom b a)
    (l : K.comp g f = K.id a) (r : K.comp f g = K.id b) : Mono K f ∧ Epi K f := by
  constructor
  · intro t u v h
    have e := congrArg (fun z : K.Hom t b => K.comp g z) h
    change K.comp g (K.comp f u) = K.comp g (K.comp f v) at e
    rwa [K.assoc,K.assoc,l,K.left,K.left] at e
  · intro t u v h
    have e := congrArg (fun z : K.Hom a t => K.comp z g) h
    change K.comp (K.comp u f) g = K.comp (K.comp v f) g at e
    rwa [← K.assoc,← K.assoc,r,K.right,K.right] at e

--@ II.2.3|D|Диэдральная группа|Симметрии правильного $n-$угольника при $n \ge 3$ имеют вид $r^is^j$, где $r$ есть поворот на один шаг, $s$ есть отражение, $j$ равно $0$ или $1$.|Пронумеруем вершины по модулю $n$.~Поворот прибавляет $1$, отражение меняет знак номера.~Соотношение $srs = r^{-1}$ позволяет перенести все отражения вправо.|s|r|s
theorem dihedralRule (G : Group A) (r s : A) (ss : G.mul s s = G.e)
    (flip : G.mul (G.mul s r) s = G.inv r) : G.mul s r = G.mul (G.inv r) s := by
  rw [← flip,G.assoc (G.mul s r),ss,G.unit]

--@ II.4.4|T|Порядок образа|При гомоморфизме порядок образа элемента конечного порядка делит исходный порядок.|Пусть $x^d = e$.~Тогда $f(x)^d = f(e) = e$.~Применяем лемму о делимости показателя в целевой группе.|x|f(x)|e
theorem imageOrder (G : Group A) (H : Group B) (f : A → B) (h : Hom G H f)
    (x : A) (d k : Nat) (o : HasOrder G x d) (p : HasOrder H (f x) k) : k ∣ d := by
  apply orderDivides H (f x) k d p
  rw [← homPow G H f h,o.2.1,homOne G H f h]

--@ II.5.3|D|Свободная абелева группа|Свободная абелева группа на $A$ задаёт единственное продолжение произвольной функции из $A$ в любую абелеву группу. Её модель состоит из конечных целочисленных комбинаций элементов $A$.|Отметим образующие $j(a)$.~В абелевой цели назначим им произвольные значения.~Конечная сумма переходит в сумму с теми же целыми коэффициентами.|A|F|H
def FreeAbelian (G : Group B) (j : A → B) :=
  Abelian G ∧ ∀ (T : Type) (H : Group T), Abelian H → ∀ u : A → T,
    ∃ h, Hom G H h ∧ h ∘ j = u ∧ ∀ k, Hom G H k → k ∘ j = u → k = h

--@ II.5.4|L|Равенство на свободных образующих|Два гомоморфизма из свободной группы совпадают, если совпадают на образующих.|Обозначим общее ограничение через $u$.~Обе стрелки продолжают $u$.~Единственность продолжения отождествляет их.|A|F|H
theorem freeExt (F : Group B) (j : A → B) (free : Free F j) (H : Group C)
    (f g : B → C) (hf : Hom F H f) (hg : Hom F H g) (eq : f ∘ j = g ∘ j) : f = g := by
  obtain ⟨_,_,_,uniq⟩ := free C H (g ∘ j)
  exact (uniq f hf eq).trans (uniq g hg rfl).symm

--@ II.7.3|L|Смежные классы ядра|Элементы $x$ и $y$ попадают в один слой гомоморфизма тогда и только тогда, когда $x^{-1}y$ принадлежит ядру.|Перенесём произведение и обращение через $f$.~Если значения совпадают, произведение равно единице.~Обратно, сократим $f(x)^{-1}$ из полученного равенства.|x|y|K
theorem kernelFiber (G : Group A) (H : Group B) (f : A → B) (h : Hom G H f) (x y : A) :
    f x = f y ↔ f (G.mul (G.inv x) y) = H.e := by
  rw [h,homInv G H f h]
  exact ⟨fun eq => by rw [eq,H.left],fun he => cancel H _ _ _ ((H.left _).trans he.symm)⟩

--@ II.7.4|L|Умножение классов|Для отношения, совместимого с умножением, произведение классов задаётся классом произведения и не зависит от представителей.|Выберем представителей $x$ и $y$.~Совместимость сохраняет класс произведения при замене обоих представителей.~Поднимем операцию на фактор.|G|G/N|G/N
def quotientMul (G : Group A) (s : Setoid A)
    (compat : ∀ a b c d, s.r a c → s.r b d → s.r (G.mul a b) (G.mul c d)) :
    Quotient s → Quotient s → Quotient s :=
  Quotient.lift₂ (fun x y => Quotient.mk s (G.mul x y))
    (fun a b c d h k => Quotient.sound (compat a b c d h k))

--@ II.8.3|T|Соответствие подгрупп фактора|Для проекции $p$ на $G/N$ подгруппы фактора соответствуют подгруппам $G$, содержащим $N$.|Прообраз подгруппы является подгруппой и содержит ядро. Образ подгруппы замкнут по произведению и обращению.~Образ прообраза возвращает подгруппу фактора по сюръективности.~Если $p(x) = p(y)$, то $x^{-1}y \in N$. Поэтому при $x \in H$ и $N \subseteq H$ получаем $y \in H$, что доказывает вторую обратимость.|N|G|G/N
theorem saturatedSubgroup (G : Group A) (Q : Group B) (p : A → B) (hp : Hom G Q p)
    (S : A → Prop) (h : Subgroup G S) (ker : ∀ z, p z = Q.e → S z) (y : A) :
    (∃ x, S x ∧ p x = p y) ↔ S y := by
  constructor
  · rintro ⟨x,hx,e⟩
    have t := h.mul x _ hx (ker _ ((kernelFiber G Q p hp x y).mp e))
    rwa [← G.assoc,G.right,G.one] at t
  · exact fun hy => ⟨y,hy,rfl⟩

--@ III.1.6|L|Произведение единиц кольца|Произведение двух обратимых элементов обратимо в любом кольце с единицей.|Пусть $u$ и $v$ обратны к $a$ и $b$.~Умножим $ab$ на $vu$ с обеих сторон.~Перегруппировка даёт единицу в обоих случаях.|a|b|ab
theorem unitProduct (R : Ring A) (a b : A) (ha : UnitOf R a) (hb : UnitOf R b) :
    UnitOf R (R.mul a b) := by
  obtain ⟨u,l,r⟩ := ha
  obtain ⟨v,m,n⟩ := hb
  exact ⟨R.mul v u,by rw [R.assoc,← R.assoc u,l,R.left,m],
    by rw [R.assoc,← R.assoc b,n,R.left,r]⟩

--@ III.4.4|T|Ядро сюръекции на поле максимально|Если гомоморфизм кольца на поле сюръективен, его ядро является максимальным идеалом.|Ядро собственное, так как единица переходит в ненулевую единицу.~Пусть больший идеал $J$ содержит $a$ с ненулевым образом. Поднимем обратный к образу $a$ до $b$.~Тогда $1 - ba$ лежит в ядре. Поскольку $ba$ лежит в $J$, единица лежит в $J$. Это исключает собственный больший идеал.|I|R|F
theorem fieldKernel (R : Ring A) (F : Ring B) (f : A → B)
    (h : RingHom R F f) (sur : Onto f) (field : Field F) :
    Maximal R (fun x => f x = F.add.e) := by
  refine ⟨kernelIdeal R F f h,fun t => field.1 (h.unit.symm.trans t),?_⟩
  intro J hj sub proper a ha
  apply Classical.byContradiction
  intro nz
  obtain ⟨v,l,_⟩ := field.2.2 (f a) nz
  obtain ⟨b,hb⟩ := sur v
  have ba : f (R.mul b a) = F.one := by rw [h.mul,hb,l]
  have diff := (kernelFiber R.add F.add f h.add _ _).mp (ba.trans h.unit.symm)
  have both := hj.1.mul _ _ (hj.2.1 b a ha) (sub _ diff)
  rw [← R.add.assoc,R.add.right,R.add.one] at both
  exact proper both

--@ III.6.4|D|Конечная порождённость|Модуль конечно порождён, если некоторое конечное семейство не содержится ни в каком собственном подмодуле.|Выберем конечный список векторов.~Проверим, что каждый подмодуль, содержащий список, совпадает со всем модулем.|S|M|M
def FiniteGeneration {R : Ring A} (M : ModOver R B) :=
  ∃ l : List B, ∀ S, Submodule M S → (∀ x, x ∈ l → S x) → ∀ x, S x


--@ II.8.4|T|Вторая теорема об изоморфизме|Для нормальной подгруппы $N$ группы $G$ и подгруппы $H$ имеем $H/(H \cap N) \cong HN/N$.|Ограничим проекцию $G \to G/N$ на $H$. Её ядро состоит из элементов $H$, лежащих в $N$.~Каждый класс $hnN$ равен $hN$. Образ ограничения равен $HN/N$.~Первая теорема даёт изоморфизм.|H|HN|G/N
theorem restrictionIso (p : A → B) (H : A → Prop) :
    Bij (induced (fun x : Subtype H => p x.val)) := firstIso _
theorem productImage (G : Group A) (Q : Group B) (p : A → B) (hp : Hom G Q p)
    (H : A → Prop) (y : B) :
    (∃ h n, H h ∧ p n = Q.e ∧ p (G.mul h n) = y) ↔ (∃ h, H h ∧ p h = y) := by
  constructor
  · rintro ⟨h,n,a,b,c⟩
    rw [hp,b,Q.unit] at c
    exact ⟨h,a,c⟩
  · rintro ⟨h,a,b⟩
    exact ⟨h,G.e,a,homOne G Q p hp,by rw [G.unit,b]⟩

--@ II.8.5|T|Третья теорема об изоморфизме|Для нормальных подгрупп $N \subseteq H$ группы $G$ выполнено $(G/N)/(H/N) \cong G/H$.|Проекция $p$ на $G/H$ постоянна на слоях проекции $q$ на $G/N$, поскольку $N \subseteq H$.~Полученное отображение $u$ из $G/N$ на $G/H$ сюръективно и имеет ядро $H/N$.~Применяем первую теорему к $u$.|G/N|G/H|Q
theorem quotientOfQuotient (p : A → B) (q : A → C) (u : C → B)
    (factor : ∀ x, u (q x) = p x) (onto : Onto p) :
    Onto u ∧ Bij (induced u) := by
  refine ⟨?_,firstIso u⟩
  intro b
  obtain ⟨a,h⟩ := onto b
  exact ⟨q a,(factor a).trans h⟩

--@ III.2.4|T|Вычисление многочлена и морфизм|Применение гомоморфизма к значению многочлена равносильно переносу всех коэффициентов и аргумента в целевое кольцо.|Для пустого списка используем сохранение нуля.~Для $a + xp(x)$ переносим сложение и умножение через $f$.~К хвосту применим индукционную гипотезу.|R[x]|S[x]|S
theorem evalMap (R : Ring A) (S : Ring B) (f : A → B) (h : RingHom R S f)
    (x : A) (l : List A) : f (eval R x l) = eval S (f x) (l.map f) := by
  induction l with
  | nil => exact mapZero R S f h
  | cons a l ih => rw [eval,h.add,h.mul,ih,List.map_cons,eval]

--@ III.7.7|L|Лемма о змее: независимость подъёма|В диаграмме модулей с точными строками, сюръективной верхней проекцией $p$ и инъективным нижним включением $j$ класс в коядре левой вертикали $u$ не зависит от подъёма.|Пусть $b$ и $b'$ поднимают $c$, а $j(d)$ и $j(d')$ равны их вертикальным образам. Разность $b' - b$ лежит в ядре $p$ и равна $i(a)$.~В левом квадрате $j(d' - d) = v(i(a)) = j(u(a))$.~Инъективность $j$ даёт $d' - d = u(a)$. Поэтому $d$ и $d'$ определяют один класс.|B|B'|A'
theorem snakeChoice {E : Type} (M : Group B) (P : Group C) (N : Group D) (Q : Group E)
    (i : A → B) (p : B → C) (u : A → D) (j : D → E) (v : B → E)
    (hp : Hom M P p) (hj : Hom N Q j) (hv : Hom M Q v)
    (ex : Exact i p P.e) (inj : Inj j) (square : ∀ a, v (i a) = j (u a))
    (b b' : B) (d d' : D) (eq : p b = p b') (h : j d = v b) (h' : j d' = v b') :
    ∃ a, u a = N.mul (N.inv d) d' := by
  obtain ⟨a,ha⟩ := (ex _).mpr ((kernelFiber M P p hp b b').mp eq)
  refine ⟨a,inj _ _ ?_⟩
  rw [← square,ha,hv,homInv M Q v hv,hj,homInv N Q j hj,h,h']

--@ III.7.8|L|Лемма о змее: точность у ядра|В диаграмме модулей с короткими точными строками ядро связующей стрелки совпадает с образом $\mathrm{ker} v \to \mathrm{ker} w$.|Если подъём $b$ принадлежит $\mathrm{ker} v$, его вертикальный образ нулевой, поэтому класс в коядре равен нулю.~Обратно, нулевой класс даёт $d = u(a)$ и $v(b) = j(u(a)) = v(i(a))$.~Вычтем $i(a)$ из $b$. Получим подъём того же $c$, уже лежащий в $\mathrm{ker} v$.|A|B|C
theorem snakeCorrection (M : Group B) (P : Group C) (Q : Group D)
    (p : B → C) (v : B → D) (hp : Hom M P p) (hv : Hom M Q v)
    (a b : B) (zero : p a = P.e) (eq : v a = v b) :
    ∃ t, p t = p b ∧ v t = Q.e := by
  refine ⟨M.mul (M.inv a) b,?_,(kernelFiber M Q v hv a b).mp eq⟩
  rw [hp,homInv M P p hp,zero]
  have e : P.e = P.inv P.e := invUnique P _ _ (P.one _)
  rw [← e,P.one]

