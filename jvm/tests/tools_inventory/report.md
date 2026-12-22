# Inventaire des classes JDK

Analyse statique de toutes les méthodes des classes ci-dessous, exécutées ou non par Jdk1, Jdk2 et Jdk3. Les classes seulement appelées (hors superclasses, interfaces et classes internes) ne sont pas parcourues.

- Classes parcourues : 46
- Instructions : 14070
- Opcodes distincts : 132
- Opcodes non gérés : 52 (1056 instructions)

## Classes, superclasses et interfaces

| Classe | Superclasse | Interfaces |
|---|---|---|
| `java/util/ArrayList` | java/util/AbstractList |  java/util/List java/util/RandomAccess java/lang/Cloneable java/io/Serializable |
| `java/lang/String` | java/lang/Object |  java/io/Serializable java/lang/Comparable java/lang/CharSequence java/lang/constant/Constable java/lang/constant/ConstantDesc |
| `java/lang/Integer` | java/lang/Number |  java/lang/Comparable java/lang/constant/Constable java/lang/constant/ConstantDesc |
| `java/lang/Object` | - |  |
| `java/util/AbstractList` | java/util/AbstractCollection |  java/util/List |
| `java/util/AbstractCollection` | java/lang/Object |  java/util/Collection |
| `java/lang/Number` | java/lang/Object |  java/io/Serializable |
| `java/lang/Comparable` | java/lang/Object |  |
| `java/lang/Iterable` | java/lang/Object |  |
| `java/util/Collection` | java/lang/Object |  java/lang/Iterable |
| `java/util/List` | java/lang/Object |  java/util/SequencedCollection |
| `java/util/RandomAccess` | java/lang/Object |  |
| `java/lang/CharSequence` | java/lang/Object |  |
| `java/lang/Cloneable` | java/lang/Object |  |
| `java/io/Serializable` | java/lang/Object |  |
| `java/util/ArrayList$ListItr` | java/util/ArrayList$Itr |  java/util/ListIterator |
| `java/util/ArrayList$Itr` | java/lang/Object |  java/util/Iterator |
| `java/util/ArrayList$SubList` | java/util/AbstractList |  java/util/RandomAccess |
| `java/util/ArrayList$ArrayListSpliterator` | java/lang/Object |  java/util/Spliterator |
| `java/util/ArrayList$SubList$2` | java/lang/Object |  java/util/Spliterator |
| `java/util/ArrayList$SubList$1` | java/lang/Object |  java/util/ListIterator |
| `java/lang/constant/Constable` | java/lang/Object |  |
| `java/lang/constant/ConstantDesc` | java/lang/Object |  |
| `java/lang/String$CaseInsensitiveComparator` | java/lang/Object |  java/util/Comparator java/io/Serializable |
| `java/lang/Integer$IntegerCache` | java/lang/Object |  |
| `java/util/AbstractList$Itr` | java/lang/Object |  java/util/Iterator |
| `java/util/AbstractList$ListItr` | java/util/AbstractList$Itr |  java/util/ListIterator |
| `java/util/AbstractList$RandomAccessSubList` | java/util/AbstractList$SubList |  java/util/RandomAccess |
| `java/util/AbstractList$SubList` | java/util/AbstractList |  |
| `java/util/AbstractList$SubList$1` | java/lang/Object |  java/util/ListIterator |
| `java/util/AbstractList$RandomAccessSpliterator` | java/lang/Object |  java/util/Spliterator |
| `java/util/SequencedCollection` | java/lang/Object |  java/util/Collection |
| `java/lang/CharSequence$1CodePointIterator` | java/lang/Object |  java/util/PrimitiveIterator$OfInt |
| `java/lang/CharSequence$1CharIterator` | java/lang/Object |  java/util/PrimitiveIterator$OfInt |
| `java/util/ListIterator` | java/lang/Object |  java/util/Iterator |
| `java/util/Iterator` | java/lang/Object |  |
| `java/util/Spliterator` | java/lang/Object |  |
| `java/util/Comparator` | java/lang/Object |  |
| `java/util/PrimitiveIterator$OfInt` | java/lang/Object |  java/util/PrimitiveIterator |
| `java/util/Spliterator$OfDouble` | java/lang/Object |  java/util/Spliterator$OfPrimitive |
| `java/util/Spliterator$OfLong` | java/lang/Object |  java/util/Spliterator$OfPrimitive |
| `java/util/Spliterator$OfInt` | java/lang/Object |  java/util/Spliterator$OfPrimitive |
| `java/util/Spliterator$OfPrimitive` | java/lang/Object |  java/util/Spliterator |
| `java/util/PrimitiveIterator` | java/lang/Object |  java/util/Iterator |
| `java/util/PrimitiveIterator$OfDouble` | java/lang/Object |  java/util/PrimitiveIterator |
| `java/util/PrimitiveIterator$OfLong` | java/lang/Object |  java/util/PrimitiveIterator |

## Opcodes non gérés par src/interp.c

| Code | Nom | Fréquence |
|---|---|---|
| 0xb9 | invokeinterface | 302 |
| 0x54 | bastore | 232 |
| 0x53 | aastore | 82 |
| 0xc0 | checkcast | 79 |
| 0x32 | aaload | 38 |
| 0x55 | castore | 37 |
| 0x33 | baload | 33 |
| 0xba | invokedynamic | 27 |
| 0xc1 | instanceof | 27 |
| 0xbd | anewarray | 26 |
| 0x85 | i2l | 25 |
| 0x91 | i2b | 25 |
| 0x94 | lcmp | 11 |
| 0x16 | lload | 10 |
| 0x34 | caload | 10 |
| 0x92 | i2c | 7 |
| 0x09 | lconst_0 | 6 |
| 0x37 | lstore | 6 |
| 0xad | lreturn | 6 |
| 0x14 | ldc2_w | 5 |
| 0x1f | lload_1 | 5 |
| 0x88 | l2i | 5 |
| 0x0a | lconst_1 | 4 |
| 0x61 | ladd | 4 |
| 0x65 | lsub | 4 |
| 0x7f | land | 4 |
| 0x79 | lshl | 3 |
| 0x21 | lload_3 | 2 |
| 0x2f | laload | 2 |
| 0x50 | lastore | 2 |
| 0x87 | i2d | 2 |
| 0x93 | i2s | 2 |
| 0xaa | tableswitch | 2 |
| 0xab | lookupswitch | 2 |
| 0xc3 | monitorexit | 2 |
| 0x1e | lload_0 | 1 |
| 0x22 | fload_0 | 1 |
| 0x23 | fload_1 | 1 |
| 0x26 | dload_0 | 1 |
| 0x40 | lstore_1 | 1 |
| 0x42 | lstore_3 | 1 |
| 0x69 | lmul | 1 |
| 0x6b | dmul | 1 |
| 0x6d | ldiv | 1 |
| 0x71 | lrem | 1 |
| 0x81 | lor | 1 |
| 0x86 | i2f | 1 |
| 0x8d | f2d | 1 |
| 0x8e | d2i | 1 |
| 0xae | freturn | 1 |
| 0xaf | dreturn | 1 |
| 0xc2 | monitorenter | 1 |

Gestion partielle dans interp.c : `newarray` (int seulement), `wide` (iinc seulement), `ldc`/`ldc_w` (int et String seulement), accès aux champs et invocations (classe utilisateur et stubs seulement).

## Tous les opcodes utilisés

| Code | Nom | Fréquence | Géré |
|---|---|---|---|
| 0x2a | aload_0 | 1449 | oui |
| 0x15 | iload | 672 | oui |
| 0xb6 | invokevirtual | 654 | oui |
| 0xb4 | getfield | 632 | oui |
| 0x10 | bipush | 625 | oui |
| 0xb8 | invokestatic | 592 | oui |
| 0x59 | dup | 557 | oui |
| 0x2b | aload_1 | 484 | oui |
| 0x1b | iload_1 | 413 | oui |
| 0x1c | iload_2 | 333 | oui |
| 0xa7 | goto | 313 | oui |
| 0x19 | aload | 310 | oui |
| 0xb9 | invokeinterface | 302 | non |
| 0x03 | iconst_0 | 301 | oui |
| 0xb0 | areturn | 297 | oui |
| 0x04 | iconst_1 | 283 | oui |
| 0xac | ireturn | 279 | oui |
| 0x1d | iload_3 | 276 | oui |
| 0xb7 | invokespecial | 254 | oui |
| 0x99 | ifeq | 248 | oui |
| 0x54 | bastore | 232 | non |
| 0x36 | istore | 225 | oui |
| 0xb5 | putfield | 224 | oui |
| 0x2c | aload_2 | 212 | oui |
| 0xbb | new | 206 | oui |
| 0xb1 | return | 171 | oui |
| 0x1a | iload_0 | 170 | oui |
| 0x84 | iinc | 164 | oui |
| 0x12 | ldc | 148 | oui |
| 0x2d | aload_3 | 146 | oui |
| 0xbf | athrow | 136 | oui |
| 0x60 | iadd | 131 | oui |
| 0x9a | ifne | 121 | oui |
| 0x3a | astore | 119 | oui |
| 0xa2 | if_icmpge | 106 | oui |
| 0x64 | isub | 100 | oui |
| 0xbe | arraylength | 97 | oui |
| 0x57 | pop | 96 | oui |
| 0xb2 | getstatic | 95 | oui |
| 0xa0 | if_icmpne | 89 | oui |
| 0x53 | aastore | 82 | non |
| 0x11 | sipush | 79 | oui |
| 0x7e | iand | 79 | oui |
| 0xc0 | checkcast | 79 | non |
| 0x3d | istore_2 | 77 | oui |
| 0x4d | astore_2 | 67 | oui |
| 0x3e | istore_3 | 64 | oui |
| 0x3c | istore_1 | 54 | oui |
| 0x9f | if_icmpeq | 51 | oui |
| 0x02 | iconst_m1 | 45 | oui |
| 0x78 | ishl | 45 | oui |
| 0x13 | ldc_w | 42 | oui |
| 0x4e | astore_3 | 42 | oui |
| 0x80 | ior | 39 | oui |
| 0x32 | aaload | 38 | non |
| 0x55 | castore | 37 | non |
| 0x3b | istore_0 | 36 | oui |
| 0xa4 | if_icmple | 36 | oui |
| 0x7c | iushr | 35 | oui |
| 0x9c | ifge | 35 | oui |
| 0xc7 | ifnonnull | 35 | oui |
| 0x33 | baload | 33 | non |
| 0x82 | ixor | 33 | oui |
| 0x05 | iconst_2 | 32 | oui |
| 0xa1 | if_icmplt | 28 | oui |
| 0xba | invokedynamic | 27 | non |
| 0xc1 | instanceof | 27 | non |
| 0xbd | anewarray | 26 | non |
| 0x07 | iconst_4 | 25 | oui |
| 0x85 | i2l | 25 | non |
| 0x91 | i2b | 25 | non |
| 0x9b | iflt | 25 | oui |
| 0xa6 | if_acmpne | 25 | oui |
| 0x4c | astore_1 | 24 | oui |
| 0x7a | ishr | 22 | oui |
| 0xbc | newarray | 22 | oui |
| 0x06 | iconst_3 | 21 | oui |
| 0x5a | dup_x1 | 21 | oui |
| 0x01 | aconst_null | 20 | oui |
| 0x74 | ineg | 20 | oui |
| 0x9e | ifle | 16 | oui |
| 0xa3 | if_icmpgt | 16 | oui |
| 0xc6 | ifnull | 15 | oui |
| 0x08 | iconst_5 | 14 | oui |
| 0xb3 | putstatic | 14 | oui |
| 0x94 | lcmp | 11 | non |
| 0x16 | lload | 10 | non |
| 0x34 | caload | 10 | non |
| 0x68 | imul | 10 | oui |
| 0x9d | ifgt | 8 | oui |
| 0x6c | idiv | 7 | oui |
| 0x92 | i2c | 7 | non |
| 0x09 | lconst_0 | 6 | non |
| 0x37 | lstore | 6 | non |
| 0xad | lreturn | 6 | non |
| 0x14 | ldc2_w | 5 | non |
| 0x1f | lload_1 | 5 | non |
| 0x88 | l2i | 5 | non |
| 0x0a | lconst_1 | 4 | non |
| 0x61 | ladd | 4 | non |
| 0x65 | lsub | 4 | non |
| 0x7f | land | 4 | non |
| 0x79 | lshl | 3 | non |
| 0x21 | lload_3 | 2 | non |
| 0x2f | laload | 2 | non |
| 0x4b | astore_0 | 2 | oui |
| 0x50 | lastore | 2 | non |
| 0x5c | dup2 | 2 | oui |
| 0x70 | irem | 2 | oui |
| 0x87 | i2d | 2 | non |
| 0x93 | i2s | 2 | non |
| 0xaa | tableswitch | 2 | non |
| 0xab | lookupswitch | 2 | non |
| 0xc3 | monitorexit | 2 | non |
| 0x1e | lload_0 | 1 | non |
| 0x22 | fload_0 | 1 | non |
| 0x23 | fload_1 | 1 | non |
| 0x26 | dload_0 | 1 | non |
| 0x40 | lstore_1 | 1 | non |
| 0x42 | lstore_3 | 1 | non |
| 0x69 | lmul | 1 | non |
| 0x6b | dmul | 1 | non |
| 0x6d | ldiv | 1 | non |
| 0x71 | lrem | 1 | non |
| 0x81 | lor | 1 | non |
| 0x86 | i2f | 1 | non |
| 0x8d | f2d | 1 | non |
| 0x8e | d2i | 1 | non |
| 0xa5 | if_acmpeq | 1 | oui |
| 0xae | freturn | 1 | non |
| 0xaf | dreturn | 1 | non |
| 0xc2 | monitorenter | 1 | non |

## Constantes chargées par ldc, ldc_w, ldc2_w (4 distinctes)

- `Class` : 7
- `Integer` : 41
- `Long` : 5
- `String` : 142

## Méthodes natives des classes parcourues (7 distinctes)

- `java/lang/Object.clone ()Ljava/lang/Object;` : 1
- `java/lang/Object.getClass ()Ljava/lang/Class;` : 1
- `java/lang/Object.hashCode ()I` : 1
- `java/lang/Object.notify ()V` : 1
- `java/lang/Object.notifyAll ()V` : 1
- `java/lang/Object.wait0 (J)V` : 1
- `java/lang/String.intern ()Ljava/lang/String;` : 1

## Méthodes externes appelées (classe non parcourue) (278 distinctes)

- `[B.clone ()Ljava/lang/Object; (invokevirtual)` : 4
- `java/io/InvalidObjectException.<init> (Ljava/lang/String;)V (invokespecial)` : 1
- `java/io/ObjectInputStream.defaultReadObject ()V (invokevirtual)` : 1
- `java/io/ObjectInputStream.readInt ()I (invokevirtual)` : 1
- `java/io/ObjectInputStream.readObject ()Ljava/lang/Object; (invokevirtual)` : 1
- `java/io/ObjectOutputStream.defaultWriteObject ()V (invokevirtual)` : 1
- `java/io/ObjectOutputStream.writeInt (I)V (invokevirtual)` : 1
- `java/io/ObjectOutputStream.writeObject (Ljava/lang/Object;)V (invokevirtual)` : 1
- `java/io/UnsupportedEncodingException.<init> (Ljava/lang/String;)V (invokespecial)` : 1
- `java/lang/AbstractStringBuilder.getCoder ()B (invokevirtual)` : 1
- `java/lang/AbstractStringBuilder.getValue ()[B (invokevirtual)` : 2
- `java/lang/AbstractStringBuilder.isLatin1 ()Z (invokevirtual)` : 1
- `java/lang/AbstractStringBuilder.length ()I (invokevirtual)` : 2
- `java/lang/AssertionError.<init> ()V (invokespecial)` : 3
- `java/lang/Character.digit (CI)I (invokestatic)` : 2
- `java/lang/Character.highSurrogate (I)C (invokestatic)` : 1
- `java/lang/Character.isBmpCodePoint (I)Z (invokestatic)` : 1
- `java/lang/Character.isHighSurrogate (C)Z (invokestatic)` : 5
- `java/lang/Character.isLowSurrogate (C)Z (invokestatic)` : 5
- `java/lang/Character.isSupplementaryCodePoint (I)Z (invokestatic)` : 2
- `java/lang/Character.isSurrogate (C)Z (invokestatic)` : 2
- `java/lang/Character.lowSurrogate (I)C (invokestatic)` : 1
- `java/lang/Character.offsetByCodePoints (Ljava/lang/CharSequence;II)I (invokestatic)` : 1
- `java/lang/Character.toCodePoint (CC)I (invokestatic)` : 3
- `java/lang/Character.valueOf (C)Ljava/lang/Character; (invokestatic)` : 1
- `java/lang/Class.desiredAssertionStatus ()Z (invokevirtual)` : 2
- `java/lang/Class.getClassLoader0 ()Ljava/lang/ClassLoader; (invokevirtual)` : 3
- `java/lang/Class.getComponentType ()Ljava/lang/Class; (invokevirtual)` : 1
- `java/lang/Class.getName ()Ljava/lang/String; (invokevirtual)` : 1
- `java/lang/Class.getPrimitiveClass (Ljava/lang/String;)Ljava/lang/Class; (invokestatic)` : 1
- `java/lang/Double.compare (DD)I (invokestatic)` : 1
- `java/lang/Double.toString (D)Ljava/lang/String; (invokestatic)` : 1
- `java/lang/Double.valueOf (D)Ljava/lang/Double; (invokestatic)` : 1
- `java/lang/Error.<init> (Ljava/lang/Throwable;)V (invokespecial)` : 2
- `java/lang/Float.toString (F)Ljava/lang/String; (invokestatic)` : 1
- `java/lang/IllegalArgumentException.<init> (Ljava/lang/String;)V (invokespecial)` : 8
- `java/lang/IllegalArgumentException.<init> (Ljava/lang/String;Ljava/lang/Throwable;)V (invokespecial)` : 2
- `java/lang/IllegalArgumentException.<init> (Ljava/lang/Throwable;)V (invokespecial)` : 2
- `java/lang/IllegalArgumentException.getCause ()Ljava/lang/Throwable; (invokevirtual)` : 2
- `java/lang/IllegalStateException.<init> ()V (invokespecial)` : 7
- `java/lang/IndexOutOfBoundsException.<init> (Ljava/lang/String;)V (invokespecial)` : 7
- `java/lang/InternalError.<init> (Ljava/lang/Throwable;)V (invokespecial)` : 1
- `java/lang/Long.compare (JJ)I (invokestatic)` : 1
- `java/lang/Long.parseLong (Ljava/lang/CharSequence;III)J (invokestatic)` : 1
- `java/lang/Long.parseLong (Ljava/lang/String;I)J (invokestatic)` : 1
- `java/lang/Long.toString (J)Ljava/lang/String; (invokestatic)` : 2
- `java/lang/Long.toUnsignedString (JI)Ljava/lang/String; (invokestatic)` : 1
- `java/lang/Long.valueOf (J)Ljava/lang/Long; (invokestatic)` : 1
- `java/lang/Math.addExact (II)I (invokestatic)` : 2
- `java/lang/Math.clamp (JII)I (invokestatic)` : 1
- `java/lang/Math.max (II)I (invokestatic)` : 4
- `java/lang/Math.min (II)I (invokestatic)` : 5
- `java/lang/Math.multiplyExact (II)I (invokestatic)` : 1
- `java/lang/NullPointerException.<init> ()V (invokespecial)` : 4
- `java/lang/NumberFormatException.<init> (Ljava/lang/String;)V (invokespecial)` : 13
- `java/lang/NumberFormatException.forCharSequence (Ljava/lang/CharSequence;III)Ljava/lang/NumberFormatException; (invokestatic)` : 4
- `java/lang/NumberFormatException.forInputString (Ljava/lang/String;I)Ljava/lang/NumberFormatException; (invokestatic)` : 7
- `java/lang/OutOfMemoryError.<init> (Ljava/lang/String;)V (invokespecial)` : 3
- `java/lang/StringBuffer.toString ()Ljava/lang/String; (invokevirtual)` : 1
- `java/lang/StringBuilder.<init> ()V (invokespecial)` : 21
- `java/lang/StringBuilder.<init> (I)V (invokespecial)` : 1
- `java/lang/StringBuilder.append (C)Ljava/lang/StringBuilder; (invokevirtual)` : 5
- `java/lang/StringBuilder.append (I)Ljava/lang/StringBuilder; (invokevirtual)` : 24
- `java/lang/StringBuilder.append (Ljava/lang/Object;)Ljava/lang/StringBuilder; (invokevirtual)` : 1
- `java/lang/StringBuilder.append (Ljava/lang/String;)Ljava/lang/StringBuilder; (invokevirtual)` : 39
- `java/lang/StringBuilder.toString ()Ljava/lang/String; (invokevirtual)` : 22
- `java/lang/StringCoding.countPositives ([BII)I (invokestatic)` : 6
- `java/lang/StringCoding.hasNegatives ([BII)Z (invokestatic)` : 7
- `java/lang/StringCoding.implEncodeISOArray ([BI[BII)I (invokestatic)` : 1
- `java/lang/StringConcatHelper.newArray (J)[B (invokestatic)` : 1
- `java/lang/StringConcatHelper.simpleConcat (Ljava/lang/Object;Ljava/lang/Object;)Ljava/lang/String; (invokestatic)` : 1
- `java/lang/StringLatin1$CharsSpliterator.<init> ([BI)V (invokespecial)` : 2
- `java/lang/StringLatin1.canEncode (C)Z (invokestatic)` : 1
- `java/lang/StringLatin1.canEncode (I)Z (invokestatic)` : 1
- `java/lang/StringLatin1.charAt ([BI)C (invokestatic)` : 1
- `java/lang/StringLatin1.compareTo ([B[B)I (invokestatic)` : 1
- `java/lang/StringLatin1.compareToCI ([B[B)I (invokestatic)` : 1
- `java/lang/StringLatin1.compareToCI_UTF16 ([B[B)I (invokestatic)` : 1
- `java/lang/StringLatin1.compareToUTF16 ([B[B)I (invokestatic)` : 1
- `java/lang/StringLatin1.equals ([B[B)Z (invokestatic)` : 1
- `java/lang/StringLatin1.getBytes ([BII[BI)V (invokestatic)` : 1
- `java/lang/StringLatin1.getChar ([BI)C (invokestatic)` : 2
- `java/lang/StringLatin1.getChars ([BII[CI)V (invokestatic)` : 1
- `java/lang/StringLatin1.hashCode ([B)I (invokestatic)` : 1
- `java/lang/StringLatin1.indexOf ([BIII)I (invokestatic)` : 2
- `java/lang/StringLatin1.indexOf ([BI[BII)I (invokestatic)` : 1
- `java/lang/StringLatin1.indexOf ([B[B)I (invokestatic)` : 1
- `java/lang/StringLatin1.indexOfNonWhitespace ([B)I (invokestatic)` : 1
- `java/lang/StringLatin1.inflate ([BII)[B (invokestatic)` : 4
- `java/lang/StringLatin1.inflate ([BI[BII)V (invokestatic)` : 4
- `java/lang/StringLatin1.inflate ([BI[CII)V (invokestatic)` : 1
- `java/lang/StringLatin1.lastIndexOf ([BII)I (invokestatic)` : 1
- `java/lang/StringLatin1.lastIndexOf ([BI[BII)I (invokestatic)` : 1
- `java/lang/StringLatin1.lastIndexOfNonWhitespace ([B)I (invokestatic)` : 1
- `java/lang/StringLatin1.lines ([B)Ljava/util/stream/Stream; (invokestatic)` : 1
- `java/lang/StringLatin1.newString ([BII)Ljava/lang/String; (invokestatic)` : 2
- `java/lang/StringLatin1.regionMatchesCI ([BI[BII)Z (invokestatic)` : 1
- `java/lang/StringLatin1.regionMatchesCI_UTF16 ([BI[BII)Z (invokestatic)` : 1
- `java/lang/StringLatin1.replace ([BCC)Ljava/lang/String; (invokestatic)` : 1
- `java/lang/StringLatin1.replace ([BI[BI[BI)Ljava/lang/String; (invokestatic)` : 1
- `java/lang/StringLatin1.strip ([B)Ljava/lang/String; (invokestatic)` : 1
- `java/lang/StringLatin1.stripLeading ([B)Ljava/lang/String; (invokestatic)` : 1
- `java/lang/StringLatin1.stripTrailing ([B)Ljava/lang/String; (invokestatic)` : 1
- `java/lang/StringLatin1.toBytes (C)[B (invokestatic)` : 2
- `java/lang/StringLatin1.toChars ([B)[C (invokestatic)` : 2
- `java/lang/StringLatin1.toLowerCase (Ljava/lang/String;[BLjava/util/Locale;)Ljava/lang/String; (invokestatic)` : 1
- `java/lang/StringLatin1.toUpperCase (Ljava/lang/String;[BLjava/util/Locale;)Ljava/lang/String; (invokestatic)` : 1
- `java/lang/StringLatin1.trim ([B)Ljava/lang/String; (invokestatic)` : 1
- `java/lang/StringUTF16$CharsSpliterator.<init> ([BI)V (invokespecial)` : 1
- `java/lang/StringUTF16$CodePointsSpliterator.<init> ([BI)V (invokespecial)` : 1
- `java/lang/StringUTF16.charAt ([BI)C (invokestatic)` : 1
- `java/lang/StringUTF16.codePointAt ([BII)I (invokestatic)` : 1
- `java/lang/StringUTF16.codePointBefore ([BI)I (invokestatic)` : 1
- `java/lang/StringUTF16.codePointCount ([BII)I (invokestatic)` : 1
- `java/lang/StringUTF16.coderFromArrayLen ([BI)B (invokestatic)` : 6
- `java/lang/StringUTF16.compareTo ([B[B)I (invokestatic)` : 1
- `java/lang/StringUTF16.compareToCI ([B[B)I (invokestatic)` : 1
- `java/lang/StringUTF16.compareToCI_Latin1 ([B[B)I (invokestatic)` : 1
- `java/lang/StringUTF16.compareToLatin1 ([B[B)I (invokestatic)` : 1
- `java/lang/StringUTF16.compress ([BII)[B (invokestatic)` : 1
- `java/lang/StringUTF16.compress ([CII)[B (invokestatic)` : 4
- `java/lang/StringUTF16.compress ([III)[B (invokestatic)` : 1
- `java/lang/StringUTF16.contentEquals ([BLjava/lang/CharSequence;I)Z (invokestatic)` : 1
- `java/lang/StringUTF16.contentEquals ([B[BI)Z (invokestatic)` : 1
- `java/lang/StringUTF16.getBytes ([BII[BI)V (invokestatic)` : 1
- `java/lang/StringUTF16.getChar ([BI)C (invokestatic)` : 10
- `java/lang/StringUTF16.getChars (II[B)I (invokestatic)` : 1
- `java/lang/StringUTF16.getChars ([BII[CI)V (invokestatic)` : 1
- `java/lang/StringUTF16.hashCode ([B)I (invokestatic)` : 1
- `java/lang/StringUTF16.indexOf ([BIII)I (invokestatic)` : 2
- `java/lang/StringUTF16.indexOf ([BI[BII)I (invokestatic)` : 1
- `java/lang/StringUTF16.indexOf ([B[B)I (invokestatic)` : 1
- `java/lang/StringUTF16.indexOfLatin1 ([BI[BII)I (invokestatic)` : 1
- `java/lang/StringUTF16.indexOfLatin1 ([B[B)I (invokestatic)` : 1
- `java/lang/StringUTF16.indexOfNonWhitespace ([B)I (invokestatic)` : 1
- `java/lang/StringUTF16.lastIndexOf ([BII)I (invokestatic)` : 1
- `java/lang/StringUTF16.lastIndexOf ([BI[BII)I (invokestatic)` : 1
- `java/lang/StringUTF16.lastIndexOfLatin1 ([BI[BII)I (invokestatic)` : 1
- `java/lang/StringUTF16.lastIndexOfNonWhitespace ([B)I (invokestatic)` : 1
- `java/lang/StringUTF16.lines ([B)Ljava/util/stream/Stream; (invokestatic)` : 1
- `java/lang/StringUTF16.newBytesFor (I)[B (invokestatic)` : 8
- `java/lang/StringUTF16.newString ([BII)Ljava/lang/String; (invokestatic)` : 2
- `java/lang/StringUTF16.putChar ([BII)V (invokestatic)` : 21
- `java/lang/StringUTF16.regionMatchesCI ([BI[BII)Z (invokestatic)` : 1
- `java/lang/StringUTF16.regionMatchesCI_Latin1 ([BI[BII)Z (invokestatic)` : 1
- `java/lang/StringUTF16.replace ([BCC)Ljava/lang/String; (invokestatic)` : 1
- `java/lang/StringUTF16.replace ([BIZ[BIZ[BIZ)Ljava/lang/String; (invokestatic)` : 1
- `java/lang/StringUTF16.strip ([B)Ljava/lang/String; (invokestatic)` : 1
- `java/lang/StringUTF16.stripLeading ([B)Ljava/lang/String; (invokestatic)` : 1
- `java/lang/StringUTF16.stripTrailing ([B)Ljava/lang/String; (invokestatic)` : 1
- `java/lang/StringUTF16.toBytes (C)[B (invokestatic)` : 2
- `java/lang/StringUTF16.toBytes ([CII)[B (invokestatic)` : 4
- `java/lang/StringUTF16.toBytes ([III)[B (invokestatic)` : 1
- `java/lang/StringUTF16.toBytesSupplementary (I)[B (invokestatic)` : 1
- `java/lang/StringUTF16.toChars ([B)[C (invokestatic)` : 2
- `java/lang/StringUTF16.toLowerCase (Ljava/lang/String;[BLjava/util/Locale;)Ljava/lang/String; (invokestatic)` : 1
- `java/lang/StringUTF16.toUpperCase (Ljava/lang/String;[BLjava/util/Locale;)Ljava/lang/String; (invokestatic)` : 1
- `java/lang/StringUTF16.trim ([B)Ljava/lang/String; (invokestatic)` : 1
- `java/lang/System.arraycopy (Ljava/lang/Object;ILjava/lang/Object;II)V (invokestatic)` : 16
- `java/lang/System.getProperty (Ljava/lang/String;)Ljava/lang/String; (invokestatic)` : 1
- `java/lang/System.getSecurityManager ()Ljava/lang/SecurityManager; (invokestatic)` : 3
- `java/lang/Thread.currentThread ()Ljava/lang/Thread; (invokestatic)` : 1
- `java/lang/Thread.getAndClearInterrupt ()Z (invokevirtual)` : 1
- `java/lang/Thread.isVirtual ()Z (invokevirtual)` : 1
- `java/lang/UnsupportedOperationException.<init> ()V (invokespecial)` : 6
- `java/lang/UnsupportedOperationException.<init> (Ljava/lang/String;)V (invokespecial)` : 1
- `java/lang/invoke/SerializedLambda.getCapturedArg (I)Ljava/lang/Object; (invokevirtual)` : 8
- `java/lang/invoke/SerializedLambda.getFunctionalInterfaceClass ()Ljava/lang/String; (invokevirtual)` : 6
- `java/lang/invoke/SerializedLambda.getFunctionalInterfaceMethodName ()Ljava/lang/String; (invokevirtual)` : 6
- `java/lang/invoke/SerializedLambda.getFunctionalInterfaceMethodSignature ()Ljava/lang/String; (invokevirtual)` : 6
- `java/lang/invoke/SerializedLambda.getImplClass ()Ljava/lang/String; (invokevirtual)` : 6
- `java/lang/invoke/SerializedLambda.getImplMethodKind ()I (invokevirtual)` : 6
- `java/lang/invoke/SerializedLambda.getImplMethodName ()Ljava/lang/String; (invokevirtual)` : 1
- `java/lang/invoke/SerializedLambda.getImplMethodSignature ()Ljava/lang/String; (invokevirtual)` : 6
- `java/lang/reflect/Array.newInstance (Ljava/lang/Class;I)Ljava/lang/Object; (invokestatic)` : 1
- `java/nio/ByteBuffer.position ()I (invokevirtual)` : 1
- `java/nio/ByteBuffer.wrap ([B)Ljava/nio/ByteBuffer; (invokestatic)` : 1
- `java/nio/ByteBuffer.wrap ([BII)Ljava/nio/ByteBuffer; (invokestatic)` : 1
- `java/nio/CharBuffer.position ()I (invokevirtual)` : 1
- `java/nio/CharBuffer.wrap ([CII)Ljava/nio/CharBuffer; (invokestatic)` : 2
- `java/nio/charset/Charset.defaultCharset ()Ljava/nio/charset/Charset; (invokestatic)` : 3
- `java/nio/charset/Charset.forName (Ljava/lang/String;)Ljava/nio/charset/Charset; (invokestatic)` : 1
- `java/nio/charset/Charset.newDecoder ()Ljava/nio/charset/CharsetDecoder; (invokevirtual)` : 2
- `java/nio/charset/Charset.newEncoder ()Ljava/nio/charset/CharsetEncoder; (invokevirtual)` : 1
- `java/nio/charset/CharsetDecoder.decode (Ljava/nio/ByteBuffer;Ljava/nio/CharBuffer;Z)Ljava/nio/charset/CoderResult; (invokevirtual)` : 1
- `java/nio/charset/CharsetDecoder.flush (Ljava/nio/CharBuffer;)Ljava/nio/charset/CoderResult; (invokevirtual)` : 1
- `java/nio/charset/CharsetDecoder.maxCharsPerByte ()F (invokevirtual)` : 3
- `java/nio/charset/CharsetDecoder.onMalformedInput (Ljava/nio/charset/CodingErrorAction;)Ljava/nio/charset/CharsetDecoder; (invokevirtual)` : 2
- `java/nio/charset/CharsetDecoder.onUnmappableCharacter (Ljava/nio/charset/CodingErrorAction;)Ljava/nio/charset/CharsetDecoder; (invokevirtual)` : 2
- `java/nio/charset/CharsetEncoder.encode (Ljava/nio/CharBuffer;Ljava/nio/ByteBuffer;Z)Ljava/nio/charset/CoderResult; (invokevirtual)` : 1
- `java/nio/charset/CharsetEncoder.flush (Ljava/nio/ByteBuffer;)Ljava/nio/charset/CoderResult; (invokevirtual)` : 1
- `java/nio/charset/CharsetEncoder.maxBytesPerChar ()F (invokevirtual)` : 1
- `java/nio/charset/CharsetEncoder.onMalformedInput (Ljava/nio/charset/CodingErrorAction;)Ljava/nio/charset/CharsetEncoder; (invokevirtual)` : 1
- `java/nio/charset/CharsetEncoder.onUnmappableCharacter (Ljava/nio/charset/CodingErrorAction;)Ljava/nio/charset/CharsetEncoder; (invokevirtual)` : 1
- `java/nio/charset/CoderResult.isUnderflow ()Z (invokevirtual)` : 4
- `java/nio/charset/CoderResult.throwException ()V (invokevirtual)` : 4
- `java/nio/charset/MalformedInputException.<init> (I)V (invokespecial)` : 1
- `java/nio/charset/UnmappableCharacterException.<init> (I)V (invokespecial)` : 1
- `java/util/Arrays.copyOf ([BI)[B (invokestatic)` : 11
- `java/util/Arrays.copyOf ([Ljava/lang/Object;I)[Ljava/lang/Object; (invokestatic)` : 9
- `java/util/Arrays.copyOf ([Ljava/lang/Object;ILjava/lang/Class;)[Ljava/lang/Object; (invokestatic)` : 2
- `java/util/Arrays.copyOfRange ([BII)[B (invokestatic)` : 10
- `java/util/Arrays.copyOfRange ([Ljava/lang/Object;II)[Ljava/lang/Object; (invokestatic)` : 1
- `java/util/Arrays.copyOfRange ([Ljava/lang/Object;IILjava/lang/Class;)[Ljava/lang/Object; (invokestatic)` : 1
- `java/util/Arrays.fill ([BB)V (invokestatic)` : 1
- `java/util/Arrays.sort ([Ljava/lang/Object;IILjava/util/Comparator;)V (invokestatic)` : 1
- `java/util/Arrays.sort ([Ljava/lang/Object;Ljava/util/Comparator;)V (invokestatic)` : 1
- `java/util/Collections.reverseOrder ()Ljava/util/Comparator; (invokestatic)` : 1
- `java/util/Collections.reverseOrder (Ljava/util/Comparator;)Ljava/util/Comparator; (invokestatic)` : 1
- `java/util/Comparators$NullComparator.<init> (ZLjava/util/Comparator;)V (invokespecial)` : 2
- `java/util/ConcurrentModificationException.<init> ()V (invokespecial)` : 36
- `java/util/Formatter.<init> ()V (invokespecial)` : 2
- `java/util/Formatter.<init> (Ljava/util/Locale;)V (invokespecial)` : 1
- `java/util/Formatter.format (Ljava/lang/String;[Ljava/lang/Object;)Ljava/util/Formatter; (invokevirtual)` : 3
- `java/util/Formatter.toString ()Ljava/lang/String; (invokevirtual)` : 3
- `java/util/ImmutableCollections$List12.<init> (Ljava/lang/Object;)V (invokespecial)` : 2
- `java/util/ImmutableCollections$List12.<init> (Ljava/lang/Object;Ljava/lang/Object;)V (invokespecial)` : 2
- `java/util/ImmutableCollections.listCopy (Ljava/util/Collection;)Ljava/util/List; (invokestatic)` : 1
- `java/util/ImmutableCollections.listFromArray ([Ljava/lang/Object;)Ljava/util/List; (invokestatic)` : 1
- `java/util/ImmutableCollections.listFromTrustedArray ([Ljava/lang/Object;)Ljava/util/List; (invokestatic)` : 8
- `java/util/Locale.getDefault ()Ljava/util/Locale; (invokestatic)` : 2
- `java/util/NoSuchElementException.<init> ()V (invokespecial)` : 16
- `java/util/NoSuchElementException.<init> (Ljava/lang/Throwable;)V (invokespecial)` : 2
- `java/util/Objects.checkFromToIndex (III)I (invokestatic)` : 3
- `java/util/Objects.checkIndex (II)I (invokestatic)` : 9
- `java/util/Objects.equals (Ljava/lang/Object;Ljava/lang/Object;)Z (invokestatic)` : 2
- `java/util/Objects.requireNonNull (Ljava/lang/Object;)Ljava/lang/Object; (invokestatic)` : 48
- `java/util/Optional.of (Ljava/lang/Object;)Ljava/util/Optional; (invokestatic)` : 2
- `java/util/ReverseOrderListView.of (Ljava/util/List;Z)Ljava/util/List; (invokestatic)` : 1
- `java/util/Spliterators.spliterator (Ljava/util/Collection;I)Ljava/util/Spliterator; (invokestatic)` : 2
- `java/util/Spliterators.spliterator (Ljava/util/PrimitiveIterator$OfInt;JI)Ljava/util/Spliterator$OfInt; (invokestatic)` : 1
- `java/util/Spliterators.spliteratorUnknownSize (Ljava/util/Iterator;I)Ljava/util/Spliterator; (invokestatic)` : 1
- `java/util/Spliterators.spliteratorUnknownSize (Ljava/util/PrimitiveIterator$OfInt;I)Ljava/util/Spliterator$OfInt; (invokestatic)` : 1
- `java/util/Tripwire.trip (Ljava/lang/Class;Ljava/lang/String;)V (invokestatic)` : 12
- `java/util/function/Consumer.accept (Ljava/lang/Object;)V (invokeinterface)` : 11
- `java/util/function/DoubleConsumer.accept (D)V (invokeinterface)` : 1
- `java/util/function/Function.apply (Ljava/lang/Object;)Ljava/lang/Object; (invokeinterface)` : 5
- `java/util/function/IntConsumer.accept (I)V (invokeinterface)` : 5
- `java/util/function/IntFunction.apply (I)Ljava/lang/Object; (invokeinterface)` : 1
- `java/util/function/LongConsumer.accept (J)V (invokeinterface)` : 1
- `java/util/function/Predicate.test (Ljava/lang/Object;)Z (invokeinterface)` : 3
- `java/util/function/ToDoubleFunction.applyAsDouble (Ljava/lang/Object;)D (invokeinterface)` : 2
- `java/util/function/ToIntFunction.applyAsInt (Ljava/lang/Object;)I (invokeinterface)` : 2
- `java/util/function/ToLongFunction.applyAsLong (Ljava/lang/Object;)J (invokeinterface)` : 2
- `java/util/function/UnaryOperator.apply (Ljava/lang/Object;)Ljava/lang/Object; (invokeinterface)` : 2
- `java/util/regex/Matcher.replaceAll (Ljava/lang/String;)Ljava/lang/String; (invokevirtual)` : 1
- `java/util/regex/Matcher.replaceFirst (Ljava/lang/String;)Ljava/lang/String; (invokevirtual)` : 1
- `java/util/regex/Pattern.compile (Ljava/lang/String;)Ljava/util/regex/Pattern; (invokestatic)` : 3
- `java/util/regex/Pattern.matcher (Ljava/lang/CharSequence;)Ljava/util/regex/Matcher; (invokevirtual)` : 2
- `java/util/regex/Pattern.matches (Ljava/lang/String;Ljava/lang/CharSequence;)Z (invokestatic)` : 1
- `java/util/regex/Pattern.split (Ljava/lang/CharSequence;I)[Ljava/lang/String; (invokevirtual)` : 1
- `java/util/regex/Pattern.splitWithDelimiters (Ljava/lang/CharSequence;I)[Ljava/lang/String; (invokevirtual)` : 1
- `java/util/stream/Collectors.joining (Ljava/lang/CharSequence;Ljava/lang/CharSequence;Ljava/lang/CharSequence;)Ljava/util/stream/Collector; (invokestatic)` : 2
- `java/util/stream/Stream.collect (Ljava/util/stream/Collector;)Ljava/lang/Object; (invokeinterface)` : 2
- `java/util/stream/Stream.map (Ljava/util/function/Function;)Ljava/util/stream/Stream; (invokeinterface)` : 4
- `java/util/stream/Stream.toList ()Ljava/util/List; (invokeinterface)` : 1
- `java/util/stream/StreamSupport.intStream (Ljava/util/Spliterator$OfInt;Z)Ljava/util/stream/IntStream; (invokestatic)` : 2
- `java/util/stream/StreamSupport.intStream (Ljava/util/function/Supplier;IZ)Ljava/util/stream/IntStream; (invokestatic)` : 2
- `java/util/stream/StreamSupport.stream (Ljava/util/Spliterator;Z)Ljava/util/stream/Stream; (invokestatic)` : 2
- `jdk/internal/access/JavaObjectInputStreamAccess.checkArray (Ljava/io/ObjectInputStream;Ljava/lang/Class;I)V (invokeinterface)` : 1
- `jdk/internal/access/SharedSecrets.getJavaObjectInputStreamAccess ()Ljdk/internal/access/JavaObjectInputStreamAccess; (invokestatic)` : 1
- `jdk/internal/misc/Blocker.begin ()J (invokestatic)` : 1
- `jdk/internal/misc/Blocker.end (J)V (invokestatic)` : 2
- `jdk/internal/misc/CDS.initializeFromArchive (Ljava/lang/Class;)V (invokestatic)` : 1
- `jdk/internal/misc/VM.getSavedProperty (Ljava/lang/String;)Ljava/lang/String; (invokestatic)` : 1
- `jdk/internal/util/ArraysSupport.mismatch ([BI[BII)I (invokestatic)` : 2
- `jdk/internal/util/ArraysSupport.mismatch ([B[BI)I (invokestatic)` : 1
- `jdk/internal/util/ArraysSupport.newLength (III)I (invokestatic)` : 2
- `jdk/internal/util/Preconditions.checkFromIndexSize (IIILjava/util/function/BiFunction;)I (invokestatic)` : 1
- `jdk/internal/util/Preconditions.checkFromToIndex (IIILjava/util/function/BiFunction;)I (invokestatic)` : 2
- `jdk/internal/util/Preconditions.checkIndex (IILjava/util/function/BiFunction;)I (invokestatic)` : 1
- `sun/nio/cs/ArrayDecoder.decode ([BII[C)I (invokeinterface)` : 1
- `sun/nio/cs/ArrayDecoder.decodeToLatin1 ([BII[B)I (invokeinterface)` : 1
- `sun/nio/cs/ArrayDecoder.isASCIICompatible ()Z (invokeinterface)` : 2
- `sun/nio/cs/ArrayDecoder.isLatin1Decodable ()Z (invokeinterface)` : 1
- `sun/nio/cs/ArrayEncoder.encodeFromLatin1 ([BII[B)I (invokeinterface)` : 1
- `sun/nio/cs/ArrayEncoder.encodeFromUTF16 ([BII[B)I (invokeinterface)` : 1
- `sun/nio/cs/ArrayEncoder.isASCIICompatible ()Z (invokeinterface)` : 1

## Méthodes appelées dans les classes parcourues (315 distinctes)

- `java/lang/CharSequence$1CharIterator.<init> (Ljava/lang/CharSequence;)V (invokespecial)` : 1
- `java/lang/CharSequence$1CharIterator.forEachRemaining (Ljava/util/function/IntConsumer;)V (invokevirtual)` : 1
- `java/lang/CharSequence$1CharIterator.hasNext ()Z (invokevirtual)` : 1
- `java/lang/CharSequence$1CodePointIterator.<init> (Ljava/lang/CharSequence;)V (invokespecial)` : 1
- `java/lang/CharSequence$1CodePointIterator.forEachRemaining (Ljava/util/function/IntConsumer;)V (invokevirtual)` : 1
- `java/lang/CharSequence.charAt (I)C (invokeinterface)` : 12
- `java/lang/CharSequence.getClass ()Ljava/lang/Class; (invokeinterface)` : 2
- `java/lang/CharSequence.length ()I (invokeinterface)` : 14
- `java/lang/CharSequence.toString ()Ljava/lang/String; (invokeinterface)` : 5
- `java/lang/Comparable.compareTo (Ljava/lang/Object;)I (invokeinterface)` : 2
- `java/lang/Integer.<init> (I)V (invokespecial)` : 2
- `java/lang/Integer.compare (II)I (invokestatic)` : 3
- `java/lang/Integer.compareTo (Ljava/lang/Integer;)I (invokevirtual)` : 1
- `java/lang/Integer.decode (Ljava/lang/String;)Ljava/lang/Integer; (invokestatic)` : 1
- `java/lang/Integer.formatUnsignedInt (II[BI)V (invokestatic)` : 1
- `java/lang/Integer.formatUnsignedIntUTF16 (II[BI)V (invokestatic)` : 1
- `java/lang/Integer.getChars (II[B)I (invokestatic)` : 1
- `java/lang/Integer.getInteger (Ljava/lang/String;Ljava/lang/Integer;)Ljava/lang/Integer; (invokestatic)` : 2
- `java/lang/Integer.hashCode (I)I (invokestatic)` : 1
- `java/lang/Integer.intValue ()I (invokevirtual)` : 2
- `java/lang/Integer.min (II)I (invokestatic)` : 3
- `java/lang/Integer.numberOfLeadingZeros (I)I (invokestatic)` : 2
- `java/lang/Integer.parallelSuffix (I)I (invokestatic)` : 6
- `java/lang/Integer.parseInt (Ljava/lang/CharSequence;III)I (invokestatic)` : 2
- `java/lang/Integer.parseInt (Ljava/lang/String;)I (invokestatic)` : 1
- `java/lang/Integer.parseInt (Ljava/lang/String;I)I (invokestatic)` : 6
- `java/lang/Integer.parseUnsignedInt (Ljava/lang/String;I)I (invokestatic)` : 1
- `java/lang/Integer.resolveConstantDesc (Ljava/lang/invoke/MethodHandles$Lookup;)Ljava/lang/Integer; (invokevirtual)` : 1
- `java/lang/Integer.reverseBytes (I)I (invokestatic)` : 1
- `java/lang/Integer.stringSize (I)I (invokestatic)` : 1
- `java/lang/Integer.toHexString (I)Ljava/lang/String; (invokestatic)` : 1
- `java/lang/Integer.toString (I)Ljava/lang/String; (invokestatic)` : 3
- `java/lang/Integer.toStringUTF16 (II)Ljava/lang/String; (invokestatic)` : 1
- `java/lang/Integer.toUnsignedLong (I)J (invokestatic)` : 6
- `java/lang/Integer.toUnsignedString0 (II)Ljava/lang/String; (invokestatic)` : 3
- `java/lang/Integer.valueOf (I)Ljava/lang/Integer; (invokestatic)` : 7
- `java/lang/Iterable.iterator ()Ljava/util/Iterator; (invokeinterface)` : 3
- `java/lang/Number.<init> ()V (invokespecial)` : 2
- `java/lang/Number.intValue ()I (invokevirtual)` : 2
- `java/lang/Object.<init> ()V (invokespecial)` : 22
- `java/lang/Object.clone ()Ljava/lang/Object; (invokespecial)` : 1
- `java/lang/Object.equals (Ljava/lang/Object;)Z (invokevirtual)` : 38
- `java/lang/Object.getClass ()Ljava/lang/Class; (invokevirtual)` : 8
- `java/lang/Object.hashCode ()I (invokevirtual)` : 3
- `java/lang/Object.toString ()Ljava/lang/String; (invokevirtual)` : 1
- `java/lang/Object.wait (J)V (invokevirtual)` : 2
- `java/lang/Object.wait0 (J)V (invokevirtual)` : 1
- `java/lang/String$CaseInsensitiveComparator.<init> ()V (invokespecial)` : 1
- `java/lang/String$CaseInsensitiveComparator.compare (Ljava/lang/String;Ljava/lang/String;)I (invokevirtual)` : 1
- `java/lang/String.<init> (Ljava/lang/AbstractStringBuilder;Ljava/lang/Void;)V (invokespecial)` : 1
- `java/lang/String.<init> (Ljava/lang/String;)V (invokespecial)` : 1
- `java/lang/String.<init> (Ljava/nio/charset/Charset;[BII)V (invokespecial)` : 6
- `java/lang/String.<init> ([BB)V (invokespecial)` : 23
- `java/lang/String.<init> ([BIII)V (invokespecial)` : 1
- `java/lang/String.<init> ([BIILjava/nio/charset/Charset;)V (invokespecial)` : 1
- `java/lang/String.<init> ([C)V (invokespecial)` : 2
- `java/lang/String.<init> ([CII)V (invokespecial)` : 3
- `java/lang/String.<init> ([CIILjava/lang/Void;)V (invokespecial)` : 2
- `java/lang/String.charAt (I)C (invokevirtual)` : 12
- `java/lang/String.checkBoundsBeginEnd (III)V (invokestatic)` : 5
- `java/lang/String.checkBoundsOffCount (III)I (invokestatic)` : 9
- `java/lang/String.checkIndex (II)V (invokestatic)` : 3
- `java/lang/String.coder ()B (invokevirtual)` : 30
- `java/lang/String.compareTo (Ljava/lang/String;)I (invokevirtual)` : 1
- `java/lang/String.contentEquals (Ljava/lang/CharSequence;)Z (invokevirtual)` : 1
- `java/lang/String.decode2 (II)C (invokestatic)` : 3
- `java/lang/String.decode3 (III)C (invokestatic)` : 1
- `java/lang/String.decode4 (IIII)I (invokestatic)` : 1
- `java/lang/String.decodeUTF8_UTF16 ([BII[BIZ)I (invokestatic)` : 4
- `java/lang/String.decodeWithDecoder (Ljava/nio/charset/CharsetDecoder;[C[BII)I (invokestatic)` : 2
- `java/lang/String.encode (Ljava/nio/charset/Charset;B[B)[B (invokestatic)` : 3
- `java/lang/String.encode8859_1 (B[B)[B (invokestatic)` : 1
- `java/lang/String.encode8859_1 (B[BZ)[B (invokestatic)` : 2
- `java/lang/String.encodeASCII (B[B)[B (invokestatic)` : 1
- `java/lang/String.encodeUTF8 (B[BZ)[B (invokestatic)` : 3
- `java/lang/String.encodeUTF8_UTF16 ([BZ)[B (invokestatic)` : 1
- `java/lang/String.encodeWithEncoder (Ljava/nio/charset/Charset;B[BZ)[B (invokestatic)` : 2
- `java/lang/String.equals (Ljava/lang/Object;)Z (invokevirtual)` : 7
- `java/lang/String.format (Ljava/lang/String;[Ljava/lang/Object;)Ljava/lang/String; (invokestatic)` : 6
- `java/lang/String.getBytes ([BIB)V (invokevirtual)` : 5
- `java/lang/String.getBytesNoRepl1 (Ljava/lang/String;Ljava/nio/charset/Charset;)[B (invokestatic)` : 1
- `java/lang/String.hashCode ()I (invokevirtual)` : 1
- `java/lang/String.indexOf (I)I (invokevirtual)` : 1
- `java/lang/String.indexOf (II)I (invokevirtual)` : 2
- `java/lang/String.indexOf (III)I (invokevirtual)` : 1
- `java/lang/String.indexOf (Ljava/lang/String;)I (invokevirtual)` : 1
- `java/lang/String.indexOf ([BBILjava/lang/String;I)I (invokestatic)` : 2
- `java/lang/String.indexOfNonWhitespace ()I (invokevirtual)` : 4
- `java/lang/String.isASCII ([B)Z (invokestatic)` : 2
- `java/lang/String.isBlank ()Z (invokevirtual)` : 1
- `java/lang/String.isEmpty ()Z (invokevirtual)` : 5
- `java/lang/String.isLatin1 ()Z (invokevirtual)` : 29
- `java/lang/String.isMalformed3 (III)Z (invokestatic)` : 1
- `java/lang/String.isMalformed3_2 (II)Z (invokestatic)` : 1
- `java/lang/String.isMalformed4 (III)Z (invokestatic)` : 1
- `java/lang/String.isMalformed4_2 (II)Z (invokestatic)` : 1
- `java/lang/String.isMalformed4_3 (I)Z (invokestatic)` : 1
- `java/lang/String.isNotContinuation (I)Z (invokestatic)` : 4
- `java/lang/String.join (Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;[Ljava/lang/String;I)Ljava/lang/String; (invokestatic)` : 2
- `java/lang/String.lastIndexOf (II)I (invokevirtual)` : 1
- `java/lang/String.lastIndexOf (Ljava/lang/String;I)I (invokevirtual)` : 1
- `java/lang/String.lastIndexOf ([BBILjava/lang/String;I)I (invokestatic)` : 1
- `java/lang/String.lastIndexOfNonWhitespace ()I (invokevirtual)` : 1
- `java/lang/String.length ()I (invokevirtual)` : 53
- `java/lang/String.lines ()Ljava/util/stream/Stream; (invokevirtual)` : 2
- `java/lang/String.lookupCharset (Ljava/lang/String;)Ljava/nio/charset/Charset; (invokestatic)` : 3
- `java/lang/String.malformed3 ([BI)I (invokestatic)` : 1
- `java/lang/String.malformed4 ([BI)I (invokestatic)` : 1
- `java/lang/String.newStringNoRepl1 ([BLjava/nio/charset/Charset;)Ljava/lang/String; (invokestatic)` : 1
- `java/lang/String.newStringUTF8NoRepl ([BIIZ)Ljava/lang/String; (invokestatic)` : 1
- `java/lang/String.nonSyncContentEquals (Ljava/lang/AbstractStringBuilder;)Z (invokevirtual)` : 2
- `java/lang/String.outdent (Ljava/util/List;)I (invokestatic)` : 1
- `java/lang/String.rangeCheck ([CII)Ljava/lang/Void; (invokestatic)` : 1
- `java/lang/String.regionMatches (ILjava/lang/String;II)Z (invokevirtual)` : 1
- `java/lang/String.regionMatches (ZILjava/lang/String;II)Z (invokevirtual)` : 1
- `java/lang/String.repeat (I)Ljava/lang/String; (invokevirtual)` : 1
- `java/lang/String.repeatCopyRest ([BIII)V (invokestatic)` : 1
- `java/lang/String.replace (CC)Ljava/lang/String; (invokevirtual)` : 1
- `java/lang/String.replaceNegatives ([BI)V (invokestatic)` : 1
- `java/lang/String.resolveConstantDesc (Ljava/lang/invoke/MethodHandles$Lookup;)Ljava/lang/String; (invokevirtual)` : 1
- `java/lang/String.safeTrim ([BIZ)[B (invokestatic)` : 2
- `java/lang/String.scale (IF)I (invokestatic)` : 4
- `java/lang/String.split (CIZ)[Ljava/lang/String; (invokevirtual)` : 1
- `java/lang/String.split (Ljava/lang/String;IZ)[Ljava/lang/String; (invokevirtual)` : 3
- `java/lang/String.startsWith (Ljava/lang/String;I)Z (invokevirtual)` : 8
- `java/lang/String.stripLeading ()Ljava/lang/String; (invokevirtual)` : 1
- `java/lang/String.substring (I)Ljava/lang/String; (invokevirtual)` : 3
- `java/lang/String.substring (II)Ljava/lang/String; (invokevirtual)` : 6
- `java/lang/String.throwMalformed (II)V (invokestatic)` : 11
- `java/lang/String.throwMalformed ([B)V (invokestatic)` : 1
- `java/lang/String.throwUnmappable (I)V (invokestatic)` : 3
- `java/lang/String.throwUnmappable ([B)V (invokestatic)` : 1
- `java/lang/String.toCharArray ()[C (invokevirtual)` : 1
- `java/lang/String.toLowerCase (Ljava/util/Locale;)Ljava/lang/String; (invokevirtual)` : 1
- `java/lang/String.toUpperCase (Ljava/util/Locale;)Ljava/lang/String; (invokevirtual)` : 1
- `java/lang/String.value ()[B (invokevirtual)` : 2
- `java/lang/String.valueOf (C)Ljava/lang/String; (invokestatic)` : 1
- `java/lang/String.valueOf (Ljava/lang/Object;)Ljava/lang/String; (invokestatic)` : 2
- `java/util/AbstractCollection.<init> ()V (invokespecial)` : 1
- `java/util/AbstractCollection.add (Ljava/lang/Object;)Z (invokevirtual)` : 1
- `java/util/AbstractCollection.contains (Ljava/lang/Object;)Z (invokevirtual)` : 1
- `java/util/AbstractCollection.finishToArray ([Ljava/lang/Object;Ljava/util/Iterator;)[Ljava/lang/Object; (invokestatic)` : 2
- `java/util/AbstractCollection.iterator ()Ljava/util/Iterator; (invokevirtual)` : 8
- `java/util/AbstractCollection.size ()I (invokevirtual)` : 3
- `java/util/AbstractList$Itr.<init> (Ljava/util/AbstractList;)V (invokespecial)` : 2
- `java/util/AbstractList$Itr.checkForComodification ()V (invokevirtual)` : 3
- `java/util/AbstractList$ListItr.<init> (Ljava/util/AbstractList;I)V (invokespecial)` : 1
- `java/util/AbstractList$ListItr.checkForComodification ()V (invokevirtual)` : 4
- `java/util/AbstractList$RandomAccessSpliterator.<init> (Ljava/util/AbstractList$RandomAccessSpliterator;II)V (invokespecial)` : 1
- `java/util/AbstractList$RandomAccessSpliterator.<init> (Ljava/util/List;)V (invokespecial)` : 1
- `java/util/AbstractList$RandomAccessSpliterator.checkAbstractListModCount (Ljava/util/AbstractList;I)V (invokestatic)` : 2
- `java/util/AbstractList$RandomAccessSpliterator.get (Ljava/util/List;I)Ljava/lang/Object; (invokestatic)` : 2
- `java/util/AbstractList$RandomAccessSpliterator.getFence ()I (invokevirtual)` : 4
- `java/util/AbstractList$RandomAccessSubList.<init> (Ljava/util/AbstractList$RandomAccessSubList;II)V (invokespecial)` : 1
- `java/util/AbstractList$RandomAccessSubList.<init> (Ljava/util/AbstractList;II)V (invokespecial)` : 1
- `java/util/AbstractList$RandomAccessSubList.subListRangeCheck (III)V (invokestatic)` : 1
- `java/util/AbstractList$SubList$1.<init> (Ljava/util/AbstractList$SubList;I)V (invokespecial)` : 1
- `java/util/AbstractList$SubList$1.hasNext ()Z (invokevirtual)` : 1
- `java/util/AbstractList$SubList$1.hasPrevious ()Z (invokevirtual)` : 1
- `java/util/AbstractList$SubList$1.nextIndex ()I (invokevirtual)` : 1
- `java/util/AbstractList$SubList$1.previousIndex ()I (invokevirtual)` : 1
- `java/util/AbstractList$SubList.<init> (Ljava/util/AbstractList$SubList;II)V (invokespecial)` : 2
- `java/util/AbstractList$SubList.<init> (Ljava/util/AbstractList;II)V (invokespecial)` : 2
- `java/util/AbstractList$SubList.addAll (ILjava/util/Collection;)Z (invokevirtual)` : 1
- `java/util/AbstractList$SubList.checkForComodification ()V (invokevirtual)` : 8
- `java/util/AbstractList$SubList.listIterator ()Ljava/util/ListIterator; (invokevirtual)` : 1
- `java/util/AbstractList$SubList.outOfBoundsMsg (I)Ljava/lang/String; (invokevirtual)` : 1
- `java/util/AbstractList$SubList.rangeCheckForAdd (I)V (invokevirtual)` : 3
- `java/util/AbstractList$SubList.subListRangeCheck (III)V (invokestatic)` : 1
- `java/util/AbstractList$SubList.updateSizeAndModCount (I)V (invokevirtual)` : 6
- `java/util/AbstractList.<init> ()V (invokespecial)` : 7
- `java/util/AbstractList.add (ILjava/lang/Object;)V (invokevirtual)` : 4
- `java/util/AbstractList.addAll (ILjava/util/Collection;)Z (invokevirtual)` : 1
- `java/util/AbstractList.get (I)Ljava/lang/Object; (invokevirtual)` : 3
- `java/util/AbstractList.iterator ()Ljava/util/Iterator; (invokevirtual)` : 1
- `java/util/AbstractList.listIterator ()Ljava/util/ListIterator; (invokevirtual)` : 2
- `java/util/AbstractList.listIterator (I)Ljava/util/ListIterator; (invokevirtual)` : 4
- `java/util/AbstractList.outOfBoundsMsg (I)Ljava/lang/String; (invokevirtual)` : 1
- `java/util/AbstractList.rangeCheckForAdd (I)V (invokevirtual)` : 2
- `java/util/AbstractList.remove (I)Ljava/lang/Object; (invokevirtual)` : 2
- `java/util/AbstractList.removeRange (II)V (invokevirtual)` : 2
- `java/util/AbstractList.set (ILjava/lang/Object;)Ljava/lang/Object; (invokevirtual)` : 2
- `java/util/AbstractList.size ()I (invokevirtual)` : 7
- `java/util/AbstractList.subListRangeCheck (III)V (invokestatic)` : 1
- `java/util/ArrayList$ArrayListSpliterator.<init> (Ljava/util/ArrayList;III)V (invokespecial)` : 3
- `java/util/ArrayList$ArrayListSpliterator.getFence ()I (invokevirtual)` : 3
- `java/util/ArrayList$ArrayListSpliterator.trySplit ()Ljava/util/ArrayList$ArrayListSpliterator; (invokevirtual)` : 1
- `java/util/ArrayList$Itr.<init> (Ljava/util/ArrayList;)V (invokespecial)` : 2
- `java/util/ArrayList$Itr.checkForComodification ()V (invokevirtual)` : 3
- `java/util/ArrayList$ListItr.<init> (Ljava/util/ArrayList;I)V (invokespecial)` : 2
- `java/util/ArrayList$ListItr.checkForComodification ()V (invokevirtual)` : 3
- `java/util/ArrayList$SubList$1.<init> (Ljava/util/ArrayList$SubList;I)V (invokespecial)` : 1
- `java/util/ArrayList$SubList$1.checkForComodification ()V (invokevirtual)` : 6
- `java/util/ArrayList$SubList$2.<init> (Ljava/util/ArrayList$SubList;)V (invokespecial)` : 1
- `java/util/ArrayList$SubList$2.getFence ()I (invokevirtual)` : 3
- `java/util/ArrayList$SubList$2.trySplit ()Ljava/util/ArrayList$ArrayListSpliterator; (invokevirtual)` : 1
- `java/util/ArrayList$SubList.<init> (Ljava/util/ArrayList$SubList;II)V (invokespecial)` : 1
- `java/util/ArrayList$SubList.<init> (Ljava/util/ArrayList;II)V (invokespecial)` : 1
- `java/util/ArrayList$SubList.add (ILjava/lang/Object;)V (invokevirtual)` : 1
- `java/util/ArrayList$SubList.addAll (ILjava/util/Collection;)Z (invokevirtual)` : 1
- `java/util/ArrayList$SubList.batchRemove (Ljava/util/Collection;Z)Z (invokevirtual)` : 2
- `java/util/ArrayList$SubList.checkForComodification ()V (invokevirtual)` : 17
- `java/util/ArrayList$SubList.indexOf (Ljava/lang/Object;)I (invokevirtual)` : 1
- `java/util/ArrayList$SubList.listIterator ()Ljava/util/ListIterator; (invokevirtual)` : 1
- `java/util/ArrayList$SubList.outOfBoundsMsg (I)Ljava/lang/String; (invokevirtual)` : 1
- `java/util/ArrayList$SubList.rangeCheckForAdd (I)V (invokevirtual)` : 3
- `java/util/ArrayList$SubList.remove (I)Ljava/lang/Object; (invokevirtual)` : 1
- `java/util/ArrayList$SubList.subListRangeCheck (III)V (invokestatic)` : 1
- `java/util/ArrayList$SubList.updateSizeAndModCount (I)V (invokevirtual)` : 6
- `java/util/ArrayList.<init> ()V (invokespecial)` : 1
- `java/util/ArrayList.add (ILjava/lang/Object;)V (invokevirtual)` : 3
- `java/util/ArrayList.add (Ljava/lang/Object;)Z (invokevirtual)` : 5
- `java/util/ArrayList.add (Ljava/lang/Object;[Ljava/lang/Object;I)V (invokevirtual)` : 1
- `java/util/ArrayList.addAll (ILjava/util/Collection;)Z (invokevirtual)` : 1
- `java/util/ArrayList.batchRemove (Ljava/util/Collection;ZII)Z (invokevirtual)` : 3
- `java/util/ArrayList.checkForComodification (I)V (invokevirtual)` : 3
- `java/util/ArrayList.elementAt ([Ljava/lang/Object;I)Ljava/lang/Object; (invokestatic)` : 6
- `java/util/ArrayList.elementData (I)Ljava/lang/Object; (invokevirtual)` : 6
- `java/util/ArrayList.equalsArrayList (Ljava/util/ArrayList;)Z (invokevirtual)` : 1
- `java/util/ArrayList.equalsRange (Ljava/util/List;II)Z (invokevirtual)` : 2
- `java/util/ArrayList.fastRemove ([Ljava/lang/Object;I)V (invokevirtual)` : 4
- `java/util/ArrayList.get (I)Ljava/lang/Object; (invokevirtual)` : 1
- `java/util/ArrayList.grow ()[Ljava/lang/Object; (invokevirtual)` : 2
- `java/util/ArrayList.grow (I)[Ljava/lang/Object; (invokevirtual)` : 4
- `java/util/ArrayList.hashCodeRange (II)I (invokevirtual)` : 2
- `java/util/ArrayList.indexOf (Ljava/lang/Object;)I (invokevirtual)` : 1
- `java/util/ArrayList.indexOfRange (Ljava/lang/Object;II)I (invokevirtual)` : 2
- `java/util/ArrayList.isClear ([JI)Z (invokestatic)` : 1
- `java/util/ArrayList.lastIndexOfRange (Ljava/lang/Object;II)I (invokevirtual)` : 2
- `java/util/ArrayList.nBits (I)[J (invokestatic)` : 1
- `java/util/ArrayList.outOfBoundsMsg (I)Ljava/lang/String; (invokevirtual)` : 1
- `java/util/ArrayList.outOfBoundsMsg (II)Ljava/lang/String; (invokestatic)` : 1
- `java/util/ArrayList.rangeCheckForAdd (I)V (invokevirtual)` : 3
- `java/util/ArrayList.remove (I)Ljava/lang/Object; (invokevirtual)` : 2
- `java/util/ArrayList.removeIf (Ljava/util/function/Predicate;II)Z (invokevirtual)` : 2
- `java/util/ArrayList.removeRange (II)V (invokevirtual)` : 1
- `java/util/ArrayList.replaceAllRange (Ljava/util/function/UnaryOperator;II)V (invokevirtual)` : 2
- `java/util/ArrayList.set (ILjava/lang/Object;)Ljava/lang/Object; (invokevirtual)` : 2
- `java/util/ArrayList.setBit ([JI)V (invokestatic)` : 1
- `java/util/ArrayList.shiftTailOverGap ([Ljava/lang/Object;II)V (invokevirtual)` : 4
- `java/util/ArrayList.size ()I (invokevirtual)` : 1
- `java/util/ArrayList.subList (II)Ljava/util/List; (invokevirtual)` : 1
- `java/util/ArrayList.subListRangeCheck (III)V (invokestatic)` : 1
- `java/util/Collection.contains (Ljava/lang/Object;)Z (invokeinterface)` : 4
- `java/util/Collection.getClass ()Ljava/lang/Class; (invokeinterface)` : 1
- `java/util/Collection.iterator ()Ljava/util/Iterator; (invokeinterface)` : 4
- `java/util/Collection.size ()I (invokeinterface)` : 2
- `java/util/Collection.spliterator ()Ljava/util/Spliterator; (invokeinterface)` : 2
- `java/util/Collection.toArray ()[Ljava/lang/Object; (invokeinterface)` : 3
- `java/util/Collection.toArray ([Ljava/lang/Object;)[Ljava/lang/Object; (invokeinterface)` : 1
- `java/util/Comparator.compare (Ljava/lang/Object;Ljava/lang/Object;)I (invokeinterface)` : 4
- `java/util/Comparator.comparing (Ljava/util/function/Function;)Ljava/util/Comparator; (invokestatic)` : 1
- `java/util/Comparator.comparing (Ljava/util/function/Function;Ljava/util/Comparator;)Ljava/util/Comparator; (invokestatic)` : 1
- `java/util/Comparator.comparingDouble (Ljava/util/function/ToDoubleFunction;)Ljava/util/Comparator; (invokestatic)` : 1
- `java/util/Comparator.comparingInt (Ljava/util/function/ToIntFunction;)Ljava/util/Comparator; (invokestatic)` : 1
- `java/util/Comparator.comparingLong (Ljava/util/function/ToLongFunction;)Ljava/util/Comparator; (invokestatic)` : 1
- `java/util/Comparator.thenComparing (Ljava/util/Comparator;)Ljava/util/Comparator; (invokeinterface)` : 5
- `java/util/Iterator.hasNext ()Z (invokeinterface)` : 25
- `java/util/Iterator.next ()Ljava/lang/Object; (invokeinterface)` : 25
- `java/util/Iterator.remove ()V (invokeinterface)` : 8
- `java/util/List.add (ILjava/lang/Object;)V (invokeinterface)` : 1
- `java/util/List.add (Ljava/lang/Object;)Z (invokeinterface)` : 1
- `java/util/List.get (I)Ljava/lang/Object; (invokeinterface)` : 4
- `java/util/List.isEmpty ()Z (invokeinterface)` : 4
- `java/util/List.iterator ()Ljava/util/Iterator; (invokeinterface)` : 2
- `java/util/List.listIterator ()Ljava/util/ListIterator; (invokeinterface)` : 3
- `java/util/List.remove (I)Ljava/lang/Object; (invokeinterface)` : 2
- `java/util/List.reversed ()Ljava/util/List; (invokeinterface)` : 1
- `java/util/List.size ()I (invokeinterface)` : 4
- `java/util/List.stream ()Ljava/util/stream/Stream; (invokeinterface)` : 1
- `java/util/List.toArray ()[Ljava/lang/Object; (invokeinterface)` : 1
- `java/util/List.toArray ([Ljava/lang/Object;)[Ljava/lang/Object; (invokeinterface)` : 1
- `java/util/ListIterator.add (Ljava/lang/Object;)V (invokeinterface)` : 1
- `java/util/ListIterator.hasNext ()Z (invokeinterface)` : 7
- `java/util/ListIterator.hasPrevious ()Z (invokeinterface)` : 2
- `java/util/ListIterator.next ()Ljava/lang/Object; (invokeinterface)` : 8
- `java/util/ListIterator.nextIndex ()I (invokeinterface)` : 3
- `java/util/ListIterator.previous ()Ljava/lang/Object; (invokeinterface)` : 3
- `java/util/ListIterator.previousIndex ()I (invokeinterface)` : 3
- `java/util/ListIterator.remove ()V (invokeinterface)` : 2
- `java/util/ListIterator.set (Ljava/lang/Object;)V (invokeinterface)` : 3
- `java/util/PrimitiveIterator$OfDouble.forEachRemaining (Ljava/util/function/DoubleConsumer;)V (invokeinterface)` : 3
- `java/util/PrimitiveIterator$OfDouble.getClass ()Ljava/lang/Class; (invokeinterface)` : 2
- `java/util/PrimitiveIterator$OfDouble.hasNext ()Z (invokeinterface)` : 1
- `java/util/PrimitiveIterator$OfDouble.next ()Ljava/lang/Double; (invokeinterface)` : 1
- `java/util/PrimitiveIterator$OfDouble.nextDouble ()D (invokeinterface)` : 2
- `java/util/PrimitiveIterator$OfInt.forEachRemaining (Ljava/util/function/IntConsumer;)V (invokeinterface)` : 3
- `java/util/PrimitiveIterator$OfInt.getClass ()Ljava/lang/Class; (invokeinterface)` : 2
- `java/util/PrimitiveIterator$OfInt.hasNext ()Z (invokeinterface)` : 1
- `java/util/PrimitiveIterator$OfInt.next ()Ljava/lang/Integer; (invokeinterface)` : 1
- `java/util/PrimitiveIterator$OfInt.nextInt ()I (invokeinterface)` : 2
- `java/util/PrimitiveIterator$OfLong.forEachRemaining (Ljava/util/function/LongConsumer;)V (invokeinterface)` : 3
- `java/util/PrimitiveIterator$OfLong.getClass ()Ljava/lang/Class; (invokeinterface)` : 2
- `java/util/PrimitiveIterator$OfLong.hasNext ()Z (invokeinterface)` : 1
- `java/util/PrimitiveIterator$OfLong.next ()Ljava/lang/Long; (invokeinterface)` : 1
- `java/util/PrimitiveIterator$OfLong.nextLong ()J (invokeinterface)` : 2
- `java/util/SequencedCollection.iterator ()Ljava/util/Iterator; (invokeinterface)` : 4
- `java/util/SequencedCollection.reversed ()Ljava/util/SequencedCollection; (invokeinterface)` : 2
- `java/util/Spliterator$OfDouble.forEachRemaining (Ljava/util/function/DoubleConsumer;)V (invokeinterface)` : 3
- `java/util/Spliterator$OfDouble.getClass ()Ljava/lang/Class; (invokeinterface)` : 2
- `java/util/Spliterator$OfDouble.tryAdvance (Ljava/util/function/DoubleConsumer;)Z (invokeinterface)` : 4
- `java/util/Spliterator$OfDouble.trySplit ()Ljava/util/Spliterator$OfDouble; (invokeinterface)` : 2
- `java/util/Spliterator$OfInt.forEachRemaining (Ljava/util/function/IntConsumer;)V (invokeinterface)` : 3
- `java/util/Spliterator$OfInt.getClass ()Ljava/lang/Class; (invokeinterface)` : 2
- `java/util/Spliterator$OfInt.tryAdvance (Ljava/util/function/IntConsumer;)Z (invokeinterface)` : 4
- `java/util/Spliterator$OfInt.trySplit ()Ljava/util/Spliterator$OfInt; (invokeinterface)` : 2
- `java/util/Spliterator$OfLong.forEachRemaining (Ljava/util/function/LongConsumer;)V (invokeinterface)` : 3
- `java/util/Spliterator$OfLong.getClass ()Ljava/lang/Class; (invokeinterface)` : 2
- `java/util/Spliterator$OfLong.tryAdvance (Ljava/util/function/LongConsumer;)Z (invokeinterface)` : 4
- `java/util/Spliterator$OfLong.trySplit ()Ljava/util/Spliterator$OfLong; (invokeinterface)` : 2
- `java/util/Spliterator$OfPrimitive.tryAdvance (Ljava/lang/Object;)Z (invokeinterface)` : 1
- `java/util/Spliterator$OfPrimitive.trySplit ()Ljava/util/Spliterator$OfPrimitive; (invokeinterface)` : 1
- `java/util/Spliterator.characteristics ()I (invokeinterface)` : 2
- `java/util/Spliterator.estimateSize ()J (invokeinterface)` : 1
- `java/util/Spliterator.tryAdvance (Ljava/util/function/Consumer;)Z (invokeinterface)` : 1

## Champs accédés (154 distinctes)

- `java/lang/AbstractStringBuilder.maybeLatin1 Z (getfield)` : 1
- `java/lang/CharSequence$1CharIterator.cur I (getfield)` : 5
- `java/lang/CharSequence$1CharIterator.cur I (putfield)` : 3
- `java/lang/CharSequence$1CharIterator.this$0 Ljava/lang/CharSequence; (getfield)` : 4
- `java/lang/CharSequence$1CharIterator.this$0 Ljava/lang/CharSequence; (putfield)` : 1
- `java/lang/CharSequence$1CodePointIterator.cur I (getfield)` : 7
- `java/lang/CharSequence$1CodePointIterator.cur I (putfield)` : 5
- `java/lang/CharSequence$1CodePointIterator.this$0 Ljava/lang/CharSequence; (getfield)` : 7
- `java/lang/CharSequence$1CodePointIterator.this$0 Ljava/lang/CharSequence; (putfield)` : 1
- `java/lang/Integer$IntegerCache.$assertionsDisabled Z (getstatic)` : 2
- `java/lang/Integer$IntegerCache.$assertionsDisabled Z (putstatic)` : 1
- `java/lang/Integer$IntegerCache.archivedCache [Ljava/lang/Integer; (getstatic)` : 7
- `java/lang/Integer$IntegerCache.archivedCache [Ljava/lang/Integer; (putstatic)` : 1
- `java/lang/Integer$IntegerCache.cache [Ljava/lang/Integer; (getstatic)` : 1
- `java/lang/Integer$IntegerCache.cache [Ljava/lang/Integer; (putstatic)` : 1
- `java/lang/Integer$IntegerCache.high I (getstatic)` : 3
- `java/lang/Integer$IntegerCache.high I (putstatic)` : 1
- `java/lang/Integer.DigitOnes [B (getstatic)` : 2
- `java/lang/Integer.DigitOnes [B (putstatic)` : 1
- `java/lang/Integer.DigitTens [B (getstatic)` : 2
- `java/lang/Integer.DigitTens [B (putstatic)` : 1
- `java/lang/Integer.TYPE Ljava/lang/Class; (putstatic)` : 1
- `java/lang/Integer.digits [C (getstatic)` : 6
- `java/lang/Integer.digits [C (putstatic)` : 1
- `java/lang/Integer.value I (getfield)` : 11
- `java/lang/Integer.value I (putfield)` : 2
- `java/lang/String.CASE_INSENSITIVE_ORDER Ljava/util/Comparator; (getstatic)` : 2
- `java/lang/String.CASE_INSENSITIVE_ORDER Ljava/util/Comparator; (putstatic)` : 1
- `java/lang/String.COMPACT_STRINGS Z (getstatic)` : 24
- `java/lang/String.COMPACT_STRINGS Z (putstatic)` : 1
- `java/lang/String.coder B (getfield)` : 12
- `java/lang/String.coder B (putfield)` : 31
- `java/lang/String.hash I (getfield)` : 2
- `java/lang/String.hash I (putfield)` : 2
- `java/lang/String.hashIsZero Z (getfield)` : 2
- `java/lang/String.hashIsZero Z (putfield)` : 2
- `java/lang/String.serialPersistentFields [Ljava/io/ObjectStreamField; (putstatic)` : 1
- `java/lang/String.value [B (getfield)` : 102
- `java/lang/String.value [B (putfield)` : 31
- `java/nio/charset/CodingErrorAction.REPLACE Ljava/nio/charset/CodingErrorAction; (getstatic)` : 6
- `java/util/AbstractList$Itr.cursor I (getfield)` : 4
- `java/util/AbstractList$Itr.cursor I (putfield)` : 3
- `java/util/AbstractList$Itr.expectedModCount I (getfield)` : 1
- `java/util/AbstractList$Itr.expectedModCount I (putfield)` : 2
- `java/util/AbstractList$Itr.lastRet I (getfield)` : 3
- `java/util/AbstractList$Itr.lastRet I (putfield)` : 3
- `java/util/AbstractList$Itr.this$0 Ljava/util/AbstractList; (getfield)` : 6
- `java/util/AbstractList$Itr.this$0 Ljava/util/AbstractList; (putfield)` : 1
- `java/util/AbstractList$ListItr.cursor I (getfield)` : 5
- `java/util/AbstractList$ListItr.cursor I (putfield)` : 3
- `java/util/AbstractList$ListItr.expectedModCount I (putfield)` : 2
- `java/util/AbstractList$ListItr.lastRet I (getfield)` : 2
- `java/util/AbstractList$ListItr.lastRet I (putfield)` : 2
- `java/util/AbstractList$ListItr.this$0 Ljava/util/AbstractList; (getfield)` : 5
- `java/util/AbstractList$ListItr.this$0 Ljava/util/AbstractList; (putfield)` : 1
- `java/util/AbstractList$RandomAccessSpliterator.$assertionsDisabled Z (getstatic)` : 1
- `java/util/AbstractList$RandomAccessSpliterator.$assertionsDisabled Z (putstatic)` : 1
- `java/util/AbstractList$RandomAccessSpliterator.alist Ljava/util/AbstractList; (getfield)` : 7
- `java/util/AbstractList$RandomAccessSpliterator.alist Ljava/util/AbstractList; (putfield)` : 2
- `java/util/AbstractList$RandomAccessSpliterator.expectedModCount I (getfield)` : 3
- `java/util/AbstractList$RandomAccessSpliterator.expectedModCount I (putfield)` : 3
- `java/util/AbstractList$RandomAccessSpliterator.fence I (getfield)` : 1
- `java/util/AbstractList$RandomAccessSpliterator.fence I (putfield)` : 3
- `java/util/AbstractList$RandomAccessSpliterator.index I (getfield)` : 4
- `java/util/AbstractList$RandomAccessSpliterator.index I (putfield)` : 5
- `java/util/AbstractList$RandomAccessSpliterator.list Ljava/util/List; (getfield)` : 4
- `java/util/AbstractList$RandomAccessSpliterator.list Ljava/util/List; (putfield)` : 2
- `java/util/AbstractList$RandomAccessSubList.size I (getfield)` : 1
- `java/util/AbstractList$SubList$1.i Ljava/util/ListIterator; (getfield)` : 7
- `java/util/AbstractList$SubList$1.i Ljava/util/ListIterator; (putfield)` : 1
- `java/util/AbstractList$SubList$1.this$0 Ljava/util/AbstractList$SubList; (getfield)` : 7
- `java/util/AbstractList$SubList$1.this$0 Ljava/util/AbstractList$SubList; (putfield)` : 1
- `java/util/AbstractList$SubList$1.val$index I (getfield)` : 1
- `java/util/AbstractList$SubList$1.val$index I (putfield)` : 1
- `java/util/AbstractList$SubList.modCount I (getfield)` : 1
- `java/util/AbstractList$SubList.modCount I (putfield)` : 3
- `java/util/AbstractList$SubList.offset I (getfield)` : 11
- `java/util/AbstractList$SubList.offset I (putfield)` : 2
- `java/util/AbstractList$SubList.parent Ljava/util/AbstractList$SubList; (getfield)` : 1
- `java/util/AbstractList$SubList.parent Ljava/util/AbstractList$SubList; (putfield)` : 2
- `java/util/AbstractList$SubList.root Ljava/util/AbstractList; (getfield)` : 11
- `java/util/AbstractList$SubList.root Ljava/util/AbstractList; (putfield)` : 2
- `java/util/AbstractList$SubList.size I (getfield)` : 10
- `java/util/AbstractList$SubList.size I (putfield)` : 3
- `java/util/AbstractList.modCount I (getfield)` : 12
- `java/util/AbstractList.modCount I (putfield)` : 1
- `java/util/ArrayList$ArrayListSpliterator.expectedModCount I (getfield)` : 3
- `java/util/ArrayList$ArrayListSpliterator.expectedModCount I (putfield)` : 2
- `java/util/ArrayList$ArrayListSpliterator.fence I (getfield)` : 2
- `java/util/ArrayList$ArrayListSpliterator.fence I (putfield)` : 2
- `java/util/ArrayList$ArrayListSpliterator.index I (getfield)` : 4
- `java/util/ArrayList$ArrayListSpliterator.index I (putfield)` : 4
- `java/util/ArrayList$ArrayListSpliterator.this$0 Ljava/util/ArrayList; (getfield)` : 9
- `java/util/ArrayList$ArrayListSpliterator.this$0 Ljava/util/ArrayList; (putfield)` : 1
- `java/util/ArrayList$Itr.cursor I (getfield)` : 3
- `java/util/ArrayList$Itr.cursor I (putfield)` : 3
- `java/util/ArrayList$Itr.expectedModCount I (getfield)` : 2
- `java/util/ArrayList$Itr.expectedModCount I (putfield)` : 2
- `java/util/ArrayList$Itr.lastRet I (getfield)` : 3
- `java/util/ArrayList$Itr.lastRet I (putfield)` : 4
- `java/util/ArrayList$Itr.this$0 Ljava/util/ArrayList; (getfield)` : 10
- `java/util/ArrayList$Itr.this$0 Ljava/util/ArrayList; (putfield)` : 1
- `java/util/ArrayList$ListItr.cursor I (getfield)` : 5
- `java/util/ArrayList$ListItr.cursor I (putfield)` : 3
- `java/util/ArrayList$ListItr.expectedModCount I (putfield)` : 1
- `java/util/ArrayList$ListItr.lastRet I (getfield)` : 2
- `java/util/ArrayList$ListItr.lastRet I (putfield)` : 2
- `java/util/ArrayList$ListItr.this$0 Ljava/util/ArrayList; (getfield)` : 4
- `java/util/ArrayList$ListItr.this$0 Ljava/util/ArrayList; (putfield)` : 1
- `java/util/ArrayList$SubList$1.cursor I (getfield)` : 8
- `java/util/ArrayList$SubList$1.cursor I (putfield)` : 6
- `java/util/ArrayList$SubList$1.expectedModCount I (getfield)` : 2
- `java/util/ArrayList$SubList$1.expectedModCount I (putfield)` : 3
- `java/util/ArrayList$SubList$1.lastRet I (getfield)` : 5
- `java/util/ArrayList$SubList$1.lastRet I (putfield)` : 6
- `java/util/ArrayList$SubList$1.this$0 Ljava/util/ArrayList$SubList; (getfield)` : 21
- `java/util/ArrayList$SubList$1.this$0 Ljava/util/ArrayList$SubList; (putfield)` : 1
- `java/util/ArrayList$SubList$1.val$index I (getfield)` : 1
- `java/util/ArrayList$SubList$1.val$index I (putfield)` : 1
- `java/util/ArrayList$SubList$2.expectedModCount I (getfield)` : 3
- `java/util/ArrayList$SubList$2.expectedModCount I (putfield)` : 1
- `java/util/ArrayList$SubList$2.fence I (getfield)` : 2
- `java/util/ArrayList$SubList$2.fence I (putfield)` : 2
- `java/util/ArrayList$SubList$2.index I (getfield)` : 4
- `java/util/ArrayList$SubList$2.index I (putfield)` : 4
- `java/util/ArrayList$SubList$2.this$0 Ljava/util/ArrayList$SubList; (getfield)` : 11
- `java/util/ArrayList$SubList$2.this$0 Ljava/util/ArrayList$SubList; (putfield)` : 1
- `java/util/ArrayList$SubList.modCount I (getfield)` : 7
- `java/util/ArrayList$SubList.modCount I (putfield)` : 3
- `java/util/ArrayList$SubList.offset I (getfield)` : 40
- `java/util/ArrayList$SubList.offset I (putfield)` : 2
- `java/util/ArrayList$SubList.parent Ljava/util/ArrayList$SubList; (getfield)` : 1
- `java/util/ArrayList$SubList.parent Ljava/util/ArrayList$SubList; (putfield)` : 2
- `java/util/ArrayList$SubList.root Ljava/util/ArrayList; (getfield)` : 34
- `java/util/ArrayList$SubList.root Ljava/util/ArrayList; (putfield)` : 2
- `java/util/ArrayList$SubList.size I (getfield)` : 27
- `java/util/ArrayList$SubList.size I (putfield)` : 3
- `java/util/ArrayList.DEFAULTCAPACITY_EMPTY_ELEMENTDATA [Ljava/lang/Object; (getstatic)` : 3
- `java/util/ArrayList.DEFAULTCAPACITY_EMPTY_ELEMENTDATA [Ljava/lang/Object; (putstatic)` : 1
- `java/util/ArrayList.EMPTY_ELEMENTDATA [Ljava/lang/Object; (getstatic)` : 4
- `java/util/ArrayList.EMPTY_ELEMENTDATA [Ljava/lang/Object; (putstatic)` : 1
- `java/util/ArrayList.elementData [Ljava/lang/Object; (getfield)` : 49
- `java/util/ArrayList.elementData [Ljava/lang/Object; (putfield)` : 12
- `java/util/ArrayList.modCount I (getfield)` : 47
- `java/util/ArrayList.modCount I (putfield)` : 15
- `java/util/ArrayList.size I (getfield)` : 63
- `java/util/ArrayList.size I (putfield)` : 8
- `java/util/Comparators$NaturalOrderComparator.INSTANCE Ljava/util/Comparators$NaturalOrderComparator; (getstatic)` : 1
- `java/util/ImmutableCollections.EMPTY_LIST Ljava/util/ImmutableCollections$ListN; (getstatic)` : 2
- `java/util/Tripwire.ENABLED Z (getstatic)` : 12
- `jdk/internal/util/Preconditions.SIOOBE_FORMATTER Ljava/util/function/BiFunction; (getstatic)` : 4
- `sun/nio/cs/ISO_8859_1.INSTANCE Lsun/nio/cs/ISO_8859_1; (getstatic)` : 5
- `sun/nio/cs/US_ASCII.INSTANCE Lsun/nio/cs/US_ASCII; (getstatic)` : 4
- `sun/nio/cs/UTF_8.INSTANCE Lsun/nio/cs/UTF_8; (getstatic)` : 4

## Types utilisés (new, anewarray, checkcast, instanceof) (86 distinctes)

- `[B (checkcast)` : 4
- `[Ljava/lang/Object; (checkcast)` : 2
- `[Ljava/lang/String; (checkcast)` : 2
- `java/io/InvalidObjectException (new)` : 1
- `java/io/ObjectStreamField (anewarray)` : 1
- `java/io/Serializable (checkcast)` : 6
- `java/io/UnsupportedEncodingException (new)` : 1
- `java/lang/AbstractStringBuilder (checkcast)` : 2
- `java/lang/AbstractStringBuilder (instanceof)` : 1
- `java/lang/AssertionError (new)` : 3
- `java/lang/CharSequence (checkcast)` : 1
- `java/lang/CharSequence$1CharIterator (new)` : 1
- `java/lang/CharSequence$1CodePointIterator (new)` : 1
- `java/lang/Comparable (checkcast)` : 2
- `java/lang/Comparable (instanceof)` : 1
- `java/lang/Error (new)` : 2
- `java/lang/IllegalArgumentException (new)` : 12
- `java/lang/IllegalStateException (new)` : 7
- `java/lang/IndexOutOfBoundsException (new)` : 7
- `java/lang/Integer (anewarray)` : 1
- `java/lang/Integer (checkcast)` : 2
- `java/lang/Integer (instanceof)` : 1
- `java/lang/Integer (new)` : 2
- `java/lang/InternalError (new)` : 1
- `java/lang/NullPointerException (new)` : 4
- `java/lang/NumberFormatException (new)` : 13
- `java/lang/Object (anewarray)` : 20
- `java/lang/OutOfMemoryError (new)` : 3
- `java/lang/String (anewarray)` : 4
- `java/lang/String (checkcast)` : 9
- `java/lang/String (instanceof)` : 2
- `java/lang/String (new)` : 29
- `java/lang/String$CaseInsensitiveComparator (new)` : 1
- `java/lang/StringBuffer (instanceof)` : 1
- `java/lang/StringBuilder (new)` : 22
- `java/lang/StringLatin1$CharsSpliterator (new)` : 2
- `java/lang/StringUTF16$CharsSpliterator (new)` : 1
- `java/lang/StringUTF16$CodePointsSpliterator (new)` : 1
- `java/lang/UnsupportedOperationException (new)` : 7
- `java/nio/charset/CharacterCodingException (checkcast)` : 2
- `java/nio/charset/Charset (checkcast)` : 2
- `java/nio/charset/MalformedInputException (checkcast)` : 1
- `java/nio/charset/MalformedInputException (instanceof)` : 1
- `java/nio/charset/MalformedInputException (new)` : 1
- `java/nio/charset/UnmappableCharacterException (checkcast)` : 1
- `java/nio/charset/UnmappableCharacterException (instanceof)` : 1
- `java/nio/charset/UnmappableCharacterException (new)` : 1
- `java/util/AbstractList (checkcast)` : 1
- `java/util/AbstractList (instanceof)` : 1
- `java/util/AbstractList$Itr (new)` : 1
- `java/util/AbstractList$ListItr (new)` : 1
- `java/util/AbstractList$RandomAccessSpliterator (new)` : 2
- `java/util/AbstractList$RandomAccessSubList (new)` : 2
- `java/util/AbstractList$SubList (new)` : 2
- `java/util/AbstractList$SubList$1 (new)` : 1
- `java/util/ArrayList (checkcast)` : 2
- `java/util/ArrayList (new)` : 1
- `java/util/ArrayList$ArrayListSpliterator (new)` : 3
- `java/util/ArrayList$Itr (new)` : 1
- `java/util/ArrayList$ListItr (new)` : 2
- `java/util/ArrayList$SubList (new)` : 2
- `java/util/ArrayList$SubList$1 (new)` : 1
- `java/util/ArrayList$SubList$2 (new)` : 1
- `java/util/Comparator (checkcast)` : 9
- `java/util/Comparators$NullComparator (new)` : 2
- `java/util/ConcurrentModificationException (new)` : 36
- `java/util/Formatter (new)` : 3
- `java/util/ImmutableCollections$List12 (new)` : 4
- `java/util/List (checkcast)` : 3
- `java/util/List (instanceof)` : 3
- `java/util/NoSuchElementException (new)` : 18
- `java/util/RandomAccess (instanceof)` : 3
- `java/util/function/DoubleConsumer (checkcast)` : 6
- `java/util/function/DoubleConsumer (instanceof)` : 3
- `java/util/function/Function (checkcast)` : 2
- `java/util/function/IntConsumer (checkcast)` : 8
- `java/util/function/IntConsumer (instanceof)` : 3
- `java/util/function/LongConsumer (checkcast)` : 6
- `java/util/function/LongConsumer (instanceof)` : 3
- `java/util/function/ToDoubleFunction (checkcast)` : 1
- `java/util/function/ToIntFunction (checkcast)` : 1
- `java/util/function/ToLongFunction (checkcast)` : 1
- `sun/nio/cs/ArrayDecoder (checkcast)` : 2
- `sun/nio/cs/ArrayDecoder (instanceof)` : 2
- `sun/nio/cs/ArrayEncoder (checkcast)` : 1
- `sun/nio/cs/ArrayEncoder (instanceof)` : 1
