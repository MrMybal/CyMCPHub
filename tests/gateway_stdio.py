"""Exercise the real Hub MCP executable with optional embedded Code Mode."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile


def check(executable, code_mode):
    with tempfile.TemporaryDirectory(prefix='hub-gateway-') as directory:
        root = Path(directory)
        (root / 'CMakeLists.txt').write_text('target_link_libraries(fixture PRIVATE CyMCP::MCP)\n')
        (root / 'mcp.json').write_text(json.dumps({'mcpServers': {
            'fixture': {'command': 'fixture-not-started', 'args': []}}}))
        (root / 'guide.md').write_text('Guide read on demand.\n')
        (root / 'docs.json').write_text(json.dumps({'enabled': True, 'entries': [{
            'id': 'guide', 'title': 'Agent guide', 'uri': 'hub://docs/guide',
            'kind': 'ai', 'format': 'markdown', 'path': 'guide.md'}]}))
        env = dict(os.environ, HOME=directory, USERPROFILE=directory, APPDATA=directory,
                   LOCALAPPDATA=directory, CODEX_HOME=directory, CYMCP_HUB_DATA=str(root / 'data'),
                   XDG_CONFIG_HOME=directory, XDG_DATA_HOME=directory)
        env.pop('CYMCP_HUB_DOCUMENTATION_INDEX', None)
        command = [executable, '--workspace', directory, '--config', str(root / 'mcp.json'),
                   '--no-port-scan', '--documentation-index', str(root / 'docs.json')]
        command.append('--code-mode' if code_mode else '--no-code-mode')
        process = subprocess.Popen(command, env=env, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                   stderr=subprocess.PIPE, text=True, encoding='utf-8')
        try:
            sequence = 0

            def rpc(method, params):
                nonlocal sequence
                sequence += 1
                process.stdin.write(json.dumps({'jsonrpc': '2.0', 'id': sequence,
                                                'method': method, 'params': params}) + '\n')
                process.stdin.flush()
                answer = json.loads(process.stdout.readline())
                assert answer['id'] == sequence and 'error' not in answer, answer
                return answer['result']

            def call(name, arguments):
                result = rpc('tools/call', {'name': name, 'arguments': arguments})
                assert not result.get('isError'), result
                return result['structuredContent']

            rpc('initialize', {'protocolVersion': '2025-11-25', 'capabilities': {},
                               'clientInfo': {'name': 'gateway-check', 'version': '1'}})
            bootstrap = rpc('tools/list', {})['tools']
            assert len(bootstrap) == (6 if code_mode else 5), bootstrap
            groups = call('cy_tools_search', {'view': 'categories'})
            names = {group['name'] for group in groups['categories']}
            assert names == {'mcp', 'skills', 'sdk', 'diagnostics', 'general'}, groups
            assert sum(group['functions'] for group in groups['categories']) == groups['total_functions']
            assert call('cy_tools_search', {'category': 'sdk'})['tools'][0]['name'] == 'sdk.scan'
            call('cy_tools_describe', {'name': 'sdk.scan'})
            scan = call('cy_tools_call', {'name': 'sdk.scan', 'arguments': {
                'path': 'CMakeLists.txt', 'includePath': False}})
            assert scan['findings'][0]['name'] == 'CyMCPSDK', scan
            docs = call('cy_tools_search', {'view': 'documentation', 'kind': 'ai'})
            assert docs['documentation'][0]['readable']
            assert 'Guide read on demand' in json.dumps(rpc('resources/read', {'uri': 'hub://docs/guide'}))
            # Multiple actual application APIs, carrying a connector ID from one to the next.
            if code_mode:
                result = call('cy_tools_execute', {'code':
                    "const s = await tools.call('mcp.list', {query:'fixture'});"
                    "const d = await tools.call('mcp.get', {id:s.servers[0].id});"
                    "return d.name;"})
                assert result == {'result': 'fixture', 'calls': 2}, result
            else:
                listed = call('cy_tools_call', {'name': 'mcp.list', 'arguments': {'query': 'fixture'}})
                item = call('cy_tools_call', {'name': 'mcp.get', 'arguments': {'id': listed['servers'][0]['id']}})
                assert item['name'] == 'fixture'
            process.stdin.close()
            assert process.wait(timeout=15) == 0, process.stderr.read()
        finally:
            if process.poll() is None:
                process.kill()
                process.wait(timeout=10)
    print('Verified actual stdio APIs, categories, documentation, chain; Code Mode:', code_mode)


def check_defaults(executable, code_mode):
    # An unrelated cwd must not affect the index in installed or moved copies.
    with tempfile.TemporaryDirectory(prefix='hub-defaults-') as directory:
        env = dict(os.environ, CYMCP_HUB_DATA=directory)
        env.pop('CYMCP_HUB_DOCUMENTATION_INDEX', None)
        for disabled in (False, True):
            command = [executable, '--no-port-scan']
            if disabled:
                command += ['--no-code-mode', '--no-documentation']
            process = subprocess.Popen(command, cwd=directory, env=env, stdin=subprocess.PIPE,
                                       stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, encoding='utf-8')
            try:
                def rpc(method, params):
                    process.stdin.write(json.dumps({'jsonrpc':'2.0','id':1,'method':method,'params':params})+'\n')
                    process.stdin.flush()
                    answer = json.loads(process.stdout.readline())
                    assert 'error' not in answer, answer
                    return answer['result']
                rpc('initialize', {'protocolVersion':'2025-11-25','capabilities':{},'clientInfo':{'name':'defaults','version':'1'}})
                tools = rpc('tools/list', {})['tools']
                assert len(tools) == (6 if code_mode and not disabled else 5)
                schema = next(tool['inputSchema'] for tool in tools if tool['name'] == 'cy_tools_search')
                assert ('documentation' in schema['properties']['view']['enum']) == (not disabled)
                if not disabled:
                    result = rpc('tools/call', {'name':'cy_tools_search','arguments':{'view':'documentation'}})
                    assert not result.get('isError'), result
                    docs = result['structuredContent']['documentation']
                    assert len(docs) == 2 and all(doc['readable'] for doc in docs), docs
                    if code_mode:
                        code = "return tools.search({view:'documentation',kind:'ai'}).documentation[0].id;"
                        result = rpc('tools/call', {'name':'cy_tools_execute','arguments':{'code':code}})
                        assert result['structuredContent'] == {'result':'ai-guide','calls':0}, result
                process.stdin.close()
                assert process.wait(timeout=15) == 0, process.stderr.read()
            finally:
                if process.poll() is None:
                    process.kill()
                    process.wait(timeout=10)
    print('Verified enabled defaults, executable-relative index and explicit opt-outs')


if __name__ == '__main__':
    check(str(Path(sys.argv[1]).resolve()), False)
    if '--code-mode' in sys.argv[2:]:
        check(str(Path(sys.argv[1]).resolve()), True)
    else:
        failed = subprocess.run([sys.argv[1], '--code-mode'], input='', text=True,
                                stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=15)
        assert failed.returncode == 1 and 'CYMCP_BUILD_CODE_MODE=ON' in failed.stderr, failed
    check_defaults(str(Path(sys.argv[1]).resolve()), '--code-mode' in sys.argv[2:])
