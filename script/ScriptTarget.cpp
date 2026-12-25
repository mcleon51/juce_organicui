#include "JuceHeader.h"

ScriptTarget::ScriptTarget(const String& name, void* ptr, const String& targetType) :
	thisPtr((int64)ptr),
	scriptTargetName(name)
{
	scriptObject = new DynamicObject();
	scriptObject.getDynamicObject()->setProperty(scriptPtrIdentifier, thisPtr);
	scriptObject.getDynamicObject()->setProperty(scriptTargetTypeIdentifier, targetType);
	scriptObject.getDynamicObject()->setMethod(ptrCompareIdentifier, ScriptTarget::checkTargetsAreTheSameFromScript);
	scriptObjectIsDirty = true;
}

ScriptTarget::~ScriptTarget()
{
	const SpinLock::ScopedLockType lock(scriptObjectLock);
	thisPtr = 0;
	if (DynamicObject* object = scriptObject.getDynamicObject())
		object->setProperty(scriptPtrIdentifier, (int64)0);
}

var ScriptTarget::getScriptObject()
{
	const auto object = scriptObject;
	refreshScriptObject({}, false);
	return object;
}

void ScriptTarget::updateScriptObject(var parent)
{
	refreshScriptObject(parent, true);
}

void ScriptTarget::refreshScriptObject(var parent, bool force)
{
	{
		const SpinLock::ScopedLockType lock(scriptObjectLock);
		// Consume the current invalidation before walking the tree. New edits stay pending.
		if (!scriptObjectIsDirty.exchange(false) && !force) return;
		updateScriptObjectInternal(parent);
	}

	scriptTargetListeners.call(&ScriptTargetListener::scriptObjectUpdated, this);
}

var ScriptTarget::checkTargetsAreTheSameFromScript(const var::NativeFunctionArgs& args)
{
	if (args.numArguments == 0) return false;
	if (!args.arguments[0].isObject()) return false;
	DynamicObject* o = args.arguments[0].getDynamicObject();
	if (o == nullptr) return false;
	if (!o->hasProperty(scriptPtrIdentifier)) return false;

	DynamicObject* d = args.thisObject.getDynamicObject();
	if (d == nullptr) return false;
	int64 oId = (int64)o->getProperty(scriptPtrIdentifier);
	int64 thisId = (int64)d->getProperty(scriptPtrIdentifier);

	return oId == thisId;
}

String ScriptTarget::getScriptTargetString()
{
	return "[" + scriptTargetName + "]";
}
