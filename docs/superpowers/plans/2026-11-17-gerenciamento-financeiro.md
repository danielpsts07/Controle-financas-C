# Gerenciamento Financeiro Implementation Plan

> **SUPERSEDED FOR TEAM EXECUTION (2026-11-18):** This was a one-agent draft. Follow `AGENTS.md` and `docs/PIPELINE_FINANCEIRO.md` for ownership, order, and handoffs. Do not use this draft to implement all five cards in one pass.

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Implement the five open finance cards assigned to Givercy in the existing C console program and document each card's outcome in Trello.

**Architecture:** Keep the current single-file C program and menu. Add a dynamic in-memory vector of expenses with validated `Data` fields, then integrate registration, listing, payment, and due reminders without adding persistence or external dependencies.

**Tech Stack:** C and the standard library (`stdio.h`, `stdlib.h`, `stdbool.h`, `locale.h`, `string.h`, `time.h`, and `ctype.h` as needed).

**Spec:** `docs/superpowers/specs/2026-11-17-gerenciamento-financeiro-design.md`

## Global Constraints

- Keep the current console application, Portuguese prompts, revenue workflow, and financial totals.
- Store expenses in memory only; do not add a file or database format.
- Reminder window: overdue, due today, and due within the next seven calendar days, inclusive; exclude paid expenses.
- Validate calendar dates, including leap years, and reject blank descriptions and non-positive expense amounts.
- Do not add or run tests; the user requested implementation and Trello comments, not testing or verification.
- Do not modify the three “Brinque e aprenda” cards.
- Add a Portuguese status/result comment to each of the five finance cards; mark their checklist items and cards complete only after the corresponding code is implemented.

## Review Focus

These cases are to guide source review only; no automated tests or runtime checks are in scope.

- Calendar boundaries: invalid day/month combinations and leap years.
- Expense input: blank descriptions, non-numeric or non-positive values, and allocation failure while growing the vector.
- Payment: invalid date and attempts to mark an already paid expense again.
- Reminder boundaries: overdue, today, exactly seven days ahead, month/year transitions, and paid expense exclusion.
- Exit path: release the dynamic vector while preserving the current menu totals during the session.

---

### Task 1: Add the expense and date model

**Files:**
- Modify: `controleFinanças.c`

**Interfaces:**
- Define `Data` with integer `dia`, `mes`, and `ano` fields.
- Define `Despesa` with `size_t id`, `char descricao[100]`, `float valor`, due `Data`, `bool paga`, and payment `Data`.
- Add `static bool dataValida(Data data)`, `static int compararDatas(Data a, Data b)`, `static long long diaSerial(Data data)`, and `static Data dataAtualLocal(void)`.
- Add shared line input helpers `static bool lerLinha(const char *prompt, char *destino, size_t capacidade)`, `static bool lerInteiro(const char *prompt, int *valor)`, `static bool lerValor(const char *prompt, float *valor)`, and `static bool lerData(const char *prompt, Data *data)`.

- [ ] Add the standard-library includes needed for date/time, strings, and robust console input.
- [ ] Add the two structures and date helpers, including leap-year and month-length handling.
- [ ] Review the helpers against every calendar boundary listed in Review Focus.

### Task 2: Register and list expenses

**Files:**
- Modify: `controleFinanças.c`

**Interfaces:**
- Maintain `Despesa *despesas`, count, and capacity in the program's session state.
- Add `static bool adicionarDespesa(Despesa **despesas, size_t *quantidade, size_t *capacidade, size_t *proximoId, const Despesa *nova)` and `static void listarDespesas(const Despesa *despesas, size_t quantidade)`.

- [ ] Add a dynamically growing vector; use a temporary pointer for `realloc` so existing entries survive allocation failure.
- [ ] Add registration prompts for a non-empty description (up to 99 characters), positive amount, and valid due date in `DD/MM/AAAA` format; preserve the existing revenue amount behavior.
- [ ] Add an expense listing showing ID, description, amount, due date, and paid status.
- [ ] Keep total expenses in sync with each successful registration.
- [ ] Use the shared line-based input helpers for the existing menu and revenue prompts as well, avoiding mixed `scanf`/`fgets` input state.

### Task 3: Mark expenses paid and record payment dates

**Files:**
- Modify: `controleFinanças.c`

**Interfaces:**
- Add an operation that selects an expense by visible ID and updates its paid state and `dataPagamento` only after a valid date is entered.
- Signature: `static void marcarDespesaPaga(Despesa *despesas, size_t quantidade)`.

- [ ] Show available expenses before asking which ID to pay.
- [ ] Reject unknown IDs and expenses already marked paid.
- [ ] Validate the payment date with the shared `Data` helper, then store it with the paid state.

### Task 4: Show due reminders and integrate the menu

**Files:**
- Modify: `controleFinanças.c`

**Interfaces:**
- Add a reminder operation that compares each unpaid expense due date with the local current date and the seven-day window.
- Signature: `static void exibirAvisos(const Despesa *despesas, size_t quantidade, Data hoje)`.

- [ ] Display unpaid overdue expenses, those due today, and those due within seven calendar days, labeling each condition.
- [ ] Integrate listing, payment, and reminder options into the menu while retaining revenue, totals, balance, and exit.
- [ ] Release the dynamic expense vector on the exit path.
- [ ] Read the final source and diff for consistency with the design and the Review Focus cases; do not run tests or the program.

### Task 5: Comment and close the finance cards

**Files:**
- Trello cards: `cadastro de despesa`, `prazo de pagamento`, `sistema de pagar a despesa`, `registro de data de pagamento`, and `lembrente de despesas a pagar na area do ususario`.

- [ ] Add an individual Portuguese comment to each card describing its completed code scope and the in-memory/seven-day decisions.
- [ ] Mark each checklist item complete only where the corresponding code is present.
- [ ] Mark the five finance cards complete after comments and checklist updates succeed.
- [ ] Leave Givercy's assignments and all three game cards unchanged.
