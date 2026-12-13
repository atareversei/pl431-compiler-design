# Regex

- Stephan Kleene invented regular expressions in 1951
- Noam Chomsky defined the Chomsky hierarchy of grammars
- Ken Thompson popularized RegExp in two practical issues of pattern matching and lexical analysis

Regular expressions (level 3 of Chomsky hierarchy - the weakest form) are implemented by finite automata (a.k.a. state machines).

## Symbols, Alphabets, and Languages

The same discussion we had in automata theory class.

## Regular Grammars

0. unrestricted -> natural languages
1. context-sensitive -> programming languages
2. context-free -> programming languages
3. regular -> regular expressions

We use RegExp as the syntactic notation (it is equivalent to BNF). Regular languages do not support nesting so they are either left-linear or right-linear.

## Finite Automata

- FA with output (the ones we studied in logic circuits)
    1. Moore machine
    2. Mealy machine
- FA without output
    1. DFA: forbids multiple different transitions.
    2. NFA: allows transitions to multiple different states.
    3. epsilon-NFA: allows multiple transitions + epsilon transition (transition without consuming anything)

RegExp is easy to be defined as epsilon-NFA then to DFA.

## FA State

```ts
class State {
    constructor({accepting=false}) {
        this.acceptings = accepting;
        this.transitonMap = new Map<string, Array<State>>;
    }

    addTransitionForSymbol(symbol: string, state: State): void {}
    getTransitionsForSymbol(symbol: string): Array<State> {}
}
```

## NFA Fragments

```ts
class NFA {
    constructor(start: State, end: State) {
        this.start = start;
        this.end = end;
    }

    test(string: string) {
        return this.start.test(string);
    }
}
```

## Concatenation Basic Machine

We use the epsilon basic machine to connect two machines to each other.

```txt
 1 ----A----> 2 . 3 ----B----> 4

 1 ----A----> 2 ----eps----> 3 ----B----> 4

```

```ts
function concat(a: NFA, b: NFA2): NFA {
    a.end.accepting = false;
    b.end.accepting = true;

    a.end.addTransitionSymbol(EPSILON, b.start);
    return new NFA(a.start, b.end);
}
```

## Union Basic Machine

```txt
    2 ----A----> 3
   /             \
 eps             eps
 /                 \
1                   6
 \                 /
 eps             eps
   \             /
    4 ----B----> 5
```

## Kleene Closure (*)

```txt
                +--------------------------+
                |                          ^
 1 ----eps----> 2 ----A----> 3 ----eps---> 4
 |                                         ^
 +-------------------eps-------------------+
```


## Complex Machines

Precedence:
1. A
2. A*
3. AB
4. A|B

## Syntactic Sugar

- A+ -> AA*
- A? -> A|eps
- [0-9] -> 0|1|2|...|9

## NFA Optimizations

We can merge the transition characters to avoid redundant repeating states.

```txt
 A+

 +------------+
 |            ^
 1 ----A----> 2
```

## NFA Table

We create the NFA table to easily create DFA tables later and implement much faster matching functions.



```txt
    2 ----A----> 3
   /             \
 eps             eps
 /                 \
1                   4
 \                 /
 eps             eps
   \             /
    5 ----B----> 6
```

  a  b  eps  
1 -  -  {1,2,5} <- starting state
2 3  -  {2}
3 -  -  {3,4}
4 -  -  {4} <- accepting state
5 -  6  {5}
6 -  -  {6,4}

## DFA Table

Looking at the previous table, our graph starts with epsilon transitions which DFA doesn't accept so we merge states and eliminate epsilon

       a    b
1,2,5  3,4  6,4
3,4    -    -
6,4    -    -

## DFA Minimization

Imagine we have a graph that can be described as:

   a  b
1  2  3 <- starting
2  2  4
3  2  3
4  2  5
5  2  3 <- accepting

We first categorize the states by being normal or accepting. Then we check to see if transitions stay within the same category or not. We stop when we don't see any changes between the current and last row. The nodes inside one category can be minimized.

0-equivalence: {1,2,3,4} {5}
1-equivalence: {1,2,3} {4} {5}
2-equivalence: {1,3} {2} {4} {5}
3-equivalence: {1,3} {2} {4} {5}

1 and 3 are equivalent and can be minimized:
     
     a  b
1,3  2  1,3 <- starting
2    2  4
4    2  5
5    2  1,3 <- accepting

This helps us implement RegExp like:
```ts
class DFA {
    // ...
    test(string: string): boolean {
        const table = this.getTransitionTable();

        let state = this.getStartingState();
        let i = 0;

        while(string[i] != null) {
            state = table.get(state).get(string[i++]);
        }

        if (!this.isAccepting(state)) {
            return false;
        }
        return true;
    }
}


```
