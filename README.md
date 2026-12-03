# expense-tracker-cpp

Controle de gastos pessoais fullstack com **backend em C++17 + SQLite** e frontend em
**HTML + JavaScript puro + Tailwind CSS**.

![Screenshot](docs/screenshot.png)

## Funcionalidades

- Cadastrar e excluir gastos com descrição, valor, data e categoria
- Filtro por mês
- Resumo do mês: total e gasto por categoria (valor, quantidade e percentual)
- Valores formatados em reais (`Intl.NumberFormat`)
- Testes unitários com GoogleTest e CI no GitHub Actions

## Decisões técnicas

- **Dinheiro em centavos (`int64`)**: valores são guardados como inteiros para evitar
  erros de arredondamento com ponto flutuante (`0.1 + 0.2 != 0.3`).
- **Prepared statements**: toda consulta usa parâmetros (`?`), então nenhum dado do
  usuário vira parte do SQL. Há um teste que tenta uma SQL injection.
- **RAII**: a conexão (`std::unique_ptr` com deleter) e os statements do SQLite são
  liberados automaticamente, mesmo quando ocorre uma exceção.
- **Validação de datas de verdade**: `2026-02-30` é rejeitado, anos bissextos são tratados.
- **Thread safety**: o cpp-httplib atende requisições em várias threads, então o
  acesso ao banco é protegido com `std::mutex`.
- **Erros inesperados viram JSON 500** em vez de derrubar o servidor.
- A lógica (validação + repositório) fica em uma biblioteca separada do servidor HTTP,
  então os testes rodam contra um SQLite em memória (`:memory:`).

## Stack

- **C++17**, CMake, SQLite3
- [cpp-httplib](https://github.com/yhirose/cpp-httplib), [nlohmann/json](https://github.com/nlohmann/json), [GoogleTest](https://github.com/google/googletest)
- Frontend: HTML, JavaScript (sem framework), Tailwind CSS

## Como rodar

Requisitos: g++ 9+ (ou clang 10+), CMake 3.24+ e a biblioteca de desenvolvimento do SQLite
(`sudo apt install libsqlite3-dev` no Ubuntu/Debian). As outras dependências são baixadas
pelo CMake.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/expense_server
```

Acesse http://localhost:8080.

| Variável | Padrão | Descrição |
|---|---|---|
| `PORT` | `8080` | Porta HTTP |
| `DB_PATH` | `expenses.db` | Arquivo do banco SQLite |
| `PUBLIC_DIR` | `public` | Pasta com os arquivos do frontend |

Com Docker:

```bash
docker build -t expense-tracker-cpp .
docker run -p 8080:8080 -v expenses-data:/data expense-tracker-cpp
```

## Testes

```bash
ctest --test-dir build --output-on-failure
```

## API

| Método | Rota | Descrição |
|---|---|---|
| `GET` | `/health` | Health check |
| `GET` | `/api/categories` | Categorias válidas |
| `GET` | `/api/expenses?month=YYYY-MM&category=` | Lista gastos |
| `POST` | `/api/expenses` | Cria um gasto |
| `GET` | `/api/expenses/{id}` | Busca um gasto |
| `DELETE` | `/api/expenses/{id}` | Remove um gasto |
| `GET` | `/api/summary?month=YYYY-MM` | Total e totais por categoria |

```bash
curl -X POST localhost:8080/api/expenses \
  -H "Content-Type: application/json" \
  -d '{"description": "Mercado", "category": "alimentacao", "amount": 89.90, "date": "2026-12-03"}'

curl "localhost:8080/api/summary?month=2026-12"
```

O valor pode ser enviado como `amount` (decimal, em reais) ou `amount_cents` (inteiro).

## Estrutura

```
src/
├── expense.hpp               # structs e serialização JSON
├── validation.hpp/.cpp       # validação da entrada (datas, categorias, valores)
├── expense_repository.hpp/.cpp  # acesso ao SQLite
└── main.cpp                  # rotas HTTP
tests/                        # GoogleTest
public/                       # frontend (index.html, app.js, app.css)
```

Para alterar os estilos: `npm install && npm run watch:css`.
