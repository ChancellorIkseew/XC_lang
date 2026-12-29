# XC spec_ru

## Базовые типы:
```
Char8(uint8_t), Char16(uint16_t), Char32(uint32_t),
Void, Bool, I8, I16, I32, I64, U8, U16, U32, U64, Size, USize, F32, F64
NullptrT, Ptr<>, UniquePtr<> (да, UniquePtr базовый, не ошибка)
Auto - не тип, ключевое слово для автовыведения типов.
// Совместимость с платформозависимыми типами C-legacy
CChar(платформозависимый char), Short, UShort, Int, UInt, Long, ULong, LongLong, ULongLong
```
```
Арифметические операции(+-*/%) возможны только между переменными одно типа.
```
## numeric_cast
```
I32 i = 100;
USize usize = USize(i); // Оба типа должны быть числовыми или символьными.
// Преобразование любых чисел и символов друг в друга допускается.
```
## ptr_cast (C++ reinterpret_cast)
```
Ptr<Char8> ptr1 = nullptr;
Ptr<U8> ptr2 = ptr_cast<U8>(ptr1); // Оба типа должны быть указателями.
// Сохраняет исходную константность/неконстантность.
// При работе с полиморфными типами не гарантируесят валидность возвращаемого указателя.
```
## bit_cast
```
F32 f = 0.f;
I32 i = bit_cast<I32>(f); // Типы могут быть любыми, но должны иметь одинаковый размер.
// Реализовать через "memcpy(&dst, &src, sizeof(T))". Не через C-style cast!!!
```
## mut_cast
```
BigData& bd1 = 0;
mut BigData& bd2 = mut_cast<mut BigData&>(bd1);
// Принимает аргументом только ссылки и указатели.
// Модификация данных, которые изначально были созданы как константные, остаётся UB — как в C и C++.
// При явно прослеживаемой передаче cxpr выдавать ошибку компиляции.

```
## int<->ptr cast
```
mut USize usize = 1000;
mut Ptr<U8> ptr = nullptr;
usize = ptr.to_int<USize>();
ptr = Ptr::from_int(usize);
```
## dynamic_cast
```
Ptr<Base> base = vec[1];
Ptr<Derived> derived = dynamic_cast<Derived>(base);
// Возвращает nullptr, если преобразование невозможно. Аналогично C++.
// Можно реализовать через сравнение указателей на таблицы виртуальных методов, чтобы не создавать RTTI.
// 
// Другой вариант синаксиса. Выбрать один вариант позже.
Ptr<Base> base = vec[1];
Ptr<Derived> derived = Derived.as<Base>; // По аналогии с ручной реализацией в C++.
```
