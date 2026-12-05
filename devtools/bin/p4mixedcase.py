# Script for adding mixed case files to a steam depot

import sys, os, md5, shutil, re, p4lib

def getUserClient():
	user = None
	client = None
	p4 = p4lib.P4()
	r = p4._p4run( ['set'] )
	if r and len(r) > 0:
		k = {}
		for kv in r[0].split( '\n' ):
			key = kv.split( '=' )[ 0 ].lower()
			if key == 'p4client':
				client = kv.split('=')[1].split(' ')[0]
			if key == 'p4user':
				user = kv.split('=')[1].split(' ')[0]
	return user, client

def findExistingCL():
	# Try to determine user and client
	user, client = getUserClient()
	if not user or not client:
		print '!!! Could not determine user or client.'
		return -1

	# Try to determine a pending image builder CL
	p4 = p4lib.P4()
	r = p4.changes( status='pending', user=user, client=client )
	if r and len(r) > 0:
		for cl in r:
			if cl.has_key( 'description' ) and cl[ 'description' ].find( 'Steam image build' ) != -1:
				return cl['change']
	return -1

def main(args):
	if len(args) != 3:
		print 'args: filepathSrc, filepathDst'
		sys.exit(1)
	filepathSrc = args[1]
	filepathDst = args[2]

	cl = findExistingCL()
	if cl == -1:
		print '!!! Could not find pending Steam image build CL.'
		sys.exit(1)

	# Does perforce know about the file at the destination. If not add it.
	p4 = p4lib.P4()
	s = p4.fstat( filepathDst )
	if len(s) == 0:
		shutil.copyfile( filepathSrc, filepathDst )
		p4.add( filepathDst, change=cl )
		return
	s = s[0]

	# Perforce knows about it. See if the perforce case is right.
	if os.path.basename( filepathDst ) != os.path.basename( s['depotFile'] ):
		# If it's currently being added it can be fixed right here
		if s.has_key('action') and s['action'] == 'add':
			p4.revert( filepathDst )
			os.unlink( filepathDst )
			shutil.copyfile( filepathSrc, filepathDst )
			p4.add( filepathDst, change=cl )
			return

		# A human needs to fix this case
		print '!!! Perforce has the wrong case for %s'
		sys.exit(1)

	# Perforce has the case right. If the file hasn't changed, nothing to do
	if md5.new(file(filepathSrc).read()).hexdigest() == md5.new(file(filepathDst).read()).hexdigest():
		return

	# The file has changed. If there is no pending action, edit the file and copy it over.
	if not s.has_key('action'):
		p4.edit( filepathDst, change=cl )
		shutil.copyfile( filepathSrc, filepathDst )
		return

	# There is a pending action. If it is add or edit, the file can be updated in place
	if s['action'] in ( 'add', 'edit' ):
		shutil.copyfile( filepathSrc, filepathDst )
		return

	# The pending action is something this script doesn't know how to deal with.
	print '!!! Unknown pending perforce action. File not updated.'

if __name__ == '__main__':
	main(sys.argv)
