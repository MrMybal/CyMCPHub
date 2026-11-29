---
id: assistant
title: Assistant and Skills
description: Open the separate chat window and collect or author reusable Skills.
section: Using CyMCPHub
order: 2
revision: 2
kind: guide
parent: inventory
previous: mcp#tools-example
next: desktop#background
---

## Work with the current tab {#chat}

**Goal:** ask about the selected connector with its context available. You need an installed/configured provider supported by the Hub, such as the Codex CLI.

1. Choose a connector in **MCP servers**, then open **Assistant**. A separate chat window appears.
2. Select and connect an available provider. The chat receives the active Hub tab and selection; verify that they match your task.
3. Use **Open in assistant** on the connector to attach its tools. Ask the assistant to inspect its schemas, then describe the action you want.

**Success:** the provider is connected and the chat refers to the intended connector. If the provider is unavailable, check its installation and sign-in outside the Hub. If connector tools fail to load, use the [MCP troubleshooting steps](doc:troubleshooting#tools).

```image
{"id":"chat-window","src":"assets/images/hub-assistant.png","alt":"Separate CyMCPHub assistant window showing the active MCP servers tab.","title":"Assistant window with the current Hub tab","controls":"minimal"}
```

## Collect or write a Skill {#skills}

In a software scan, check the discovered `SKILL.md` files. From a connector's **Skills** tab, collect Markdown exposed as a resource or through `search_skills` and `get_skill`. The **Skills** library lets you open and copy collected documents.

Use **Create with assistant** to prepare a request for a new Skill for the selected connector. Ask the assistant to review the tool descriptions and save a Markdown document with YAML `name` and `description` fields. Review the saved text before using it in another client.

**Success:** the Skill appears in the library and its Markdown describes the intended connector. Collecting or writing a Skill stores instructions; it does not execute the task described in those instructions. Your collected documents use the [shared data folder](doc:desktop#data).
