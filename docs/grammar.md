program        → declaration* EOF ;
declaration    → "var" IDENTIFIER ( "=" expression )? ";"
               | statement ;
statement      → expression ( ";" | EOF ) ;
expression     → assignment ;
assignment     → IDENTIFIER "=" assignment
               | equality ;
equality       → comparison ( ( "!=" | "==" ) comparison )? ;
comparison     → term ( ( ">" | ">=" | "<" | "<=" ) term )? ;
term           → factor ( ( "-" | "+" ) factor )* ;
factor         → unary ( ( "/" | "*" ) unary )* ;
unary          → ( "!" | "+" | "-" ) unary
               | primary ;
primary        → NUMBER | IDENTIFIER | "true" | "false" | "nil"
               | "(" expression ")" ;

# Variables y estado

Las declaraciones introducen un nombre en el entorno del intérprete:

```text
var x = 5;
var empty;
```

Una declaración sin inicializador guarda `nil`. La asignación actualiza una
variable existente y es asociativa por la derecha, de modo que `a = b = 3`
asigna el mismo valor a ambos nombres. Leer o asignar un nombre no declarado
produce un error con la posición del identificador.

Las declaraciones siempre terminan en `;`. Una expresión final puede omitirlo
para que entradas del REPL como `x * 2` sigan siendo válidas.

# Recuperación de errores

Al encontrar un error sintáctico en un programa, el parser descarta tokens hasta
el siguiente `;` o hasta una nueva declaración `var`. Después continúa con la
siguiente declaración y, al terminar, reporta todos los errores encontrados sin
producir un AST ejecutable.

Se muestran como máximo diez diagnósticos completos. Los errores adicionales se
cuentan y se indican como suprimidos para evitar una salida excesiva causada por
errores en cascada.
