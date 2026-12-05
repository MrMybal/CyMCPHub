// Function body for cy_tools_execute({code: <this text>, input: {query: "notes"}}).
// Executed inside CyMCPHub; only the final projection is returned to the agent.
const listing = await tools.call('mcp.list', {query: input.query || ''});
const applications = [];
for (const server of listing.servers) {
  const detail = await tools.call('mcp.get', {id: server.id});
  applications.push({id: detail.id, name: detail.name, status: detail.status});
}
return applications;
